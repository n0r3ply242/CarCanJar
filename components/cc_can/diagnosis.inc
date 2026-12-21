/* Private to cc_can.c: the only active session owns TWAI exclusively. */
#include "obd.h"
#include <stdatomic.h>
#include "diagnosis.h"
#include "cc_hal.h"
#include <stdlib.h>
static atomic_flag owner = ATOMIC_FLAG_INIT;
static atomic_bool scanning;
static atomic_bool cancelled;
static atomic_uint progress;
static atomic_bool transport_fault;
unsigned diag_progress(void) { return progress; }

esp_err_t cc_can_start(uint32_t rate)
{
    if (transport_fault || atomic_flag_test_and_set(&owner)) return ESP_ERR_INVALID_STATE;
    esp_err_t err = passive_start(rate);
    atomic_flag_clear(&owner);
    return err;
}

esp_err_t cc_can_stop(void)
{
    if (transport_fault || atomic_flag_test_and_set(&owner)) return ESP_ERR_INVALID_STATE;
    esp_err_t err = passive_stop();
    atomic_flag_clear(&owner);
    return err;
}

bool diag_busy(void) { return scanning; }
void diag_cancel(void) { cancelled = true; }

static bool healthy(void)
{
    twai_status_info_t st;
    return twai_get_status_info(&st) == ESP_OK && st.state == TWAI_STATE_RUNNING &&
           !st.tx_failed_count && !st.bus_error_count && !st.rx_missed_count &&
           !st.rx_overrun_count && !st.tx_error_counter && !st.rx_error_counter;
}

/* Only functional read queries or flow control for an accepted response. */
static bool send_read(unsigned q, unsigned responder)
{
    if (cancelled || !healthy()) return false;
    twai_message_t msg = {.identifier=0x7df, .data_length_code=8};
    msg.ss = 1;
    if (responder) {
        if (responder < 0x7e8 || responder > 0x7ef) return false;
        msg.identifier = responder - 8;
        msg.data[0] = 0x30;
        msg.data[2] = 5;
    } else if (!obd_request(q,msg.data)) return false;
    uint32_t flags = 0;
    return twai_transmit(&msg,0)==ESP_OK &&
           twai_read_alerts(&flags,pdMS_TO_TICKS(100))==ESP_OK &&
           flags == TWAI_ALERT_TX_SUCCESS && healthy();
}

static void interrogate(obd_scan *scan)
{
    for (unsigned q=0; q<QUERIES; q++) {
        if (q>=TEMP && q<=SPEED) {
            bool freeze = false;
            for (int i=0;i<8;i++) {
                obd_reply *r=&scan->replies[FREEZE][i];
                if (obd_valid(r,FREEZE) && (r->bytes[3] || r->bytes[4])) freeze=true;
            }
            if (!freeze) continue;
        }
        /* Only request optional current-data PIDs advertised by a responder. */
        if (q>PID00) {
            unsigned base=q==PID20?PID00:q==PID40?PID20:PID00;
            unsigned bit=q==PID20||q==PID40?32:q==LIVE_TEMP?5:q==LIVE_RPM?12:13;
            bool exists=false;
            for (unsigned i=0;i<8;i++) {
                obd_reply *r=&scan->replies[base][i];
                if (obd_valid(r,base) && (r->bytes[2+(bit-1)/8]&(0x80u>>((bit-1)%8)))) exists=true;
            }
            if (!exists) continue;
        }
        if (cancelled) return;
        if (!send_read(q,0)) {
            scan->fault="CAN-Sendefehler oder kein ACK. Verbindung prüfen.";
            return;
        }
        scan->attempted=q+1;
        scan->sent_mask|=1u<<q;
        int64_t start=esp_timer_get_time(), end=start+550000;
        while (esp_timer_get_time()<end && !cancelled) {
            twai_message_t m;
            if (!healthy()) {
                scan->fault="CAN-Busfehler oder Empfangsverlust";
                return;
            }
            if (twai_receive(&m,pdMS_TO_TICKS(20))!=ESP_OK) continue;
            if (m.extd || m.rtr || m.identifier<0x7e8 || m.identifier>0x7ef) continue;
            obd_reply *r=&scan->replies[q][m.identifier-0x7e8];
            if (m.data_length_code>8 || !m.data_length_code) continue;
            if (!r->seen) r->first_ms=(uint32_t)((esp_timer_get_time()-start)/1000);
            r->seen=true;
            r->last_dlc=m.data_length_code;
            memcpy(r->last_frame,m.data,m.data_length_code);
            if (obd_feed(r,q,m.data,m.data_length_code)) {
                if (!send_read(q,m.identifier)) {
                    scan->fault="ISO-TP-Flusskontrolle fehlgeschlagen";
                    return;
                }
                if (end < start+1800000) end=start+1800000;
            }
            if (r->pending) end=start+5000000;
        }
    }
}

/* A scan owns the controller. Passive windows never ACK or transmit. */
static bool scan_timing(uint32_t rate,twai_timing_config_t *t)
{
    if (rate!=83333) return timing_for(rate,t);
    /* 80 MHz / (48 * (1+15+4)) = 83 1/3 kbit/s, 80% sample point.
       ESP-IDF legacy TWAI: ESP32-S3 supports even BRP. Passive only. */
    *t=(twai_timing_config_t)TWAI_TIMING_CONFIG_100KBITS();
    t->brp=48; t->quanta_resolution_hz=0; t->tseg_1=15; t->tseg_2=4; t->sjw=1;
    return true;
}
static bool open_bus(uint32_t rate,bool active)
{
    twai_timing_config_t t;
    if (!scan_timing(rate,&t)) return false;
    twai_general_config_t g=TWAI_GENERAL_CONFIG_DEFAULT(TOCA_CAN_TX,TOCA_CAN_RX,active?TWAI_MODE_NORMAL:TWAI_MODE_LISTEN_ONLY);
    g.rx_queue_len=512; g.tx_queue_len=0;
    g.alerts_enabled=active?(TWAI_ALERT_TX_SUCCESS|TWAI_ALERT_TX_FAILED|TWAI_ALERT_BUS_OFF|TWAI_ALERT_BUS_ERROR):TWAI_ALERT_NONE;
#if CONFIG_TWAI_ISR_IN_IRAM
    g.intr_flags=ESP_INTR_FLAG_IRAM;
#endif
    twai_filter_config_t f=TWAI_FILTER_CONFIG_ACCEPT_ALL();
    if (active) {
        f.acceptance_code=0x7e8u<<21;
        f.acceptance_mask=~(0x7f8u<<21);
    }
    if (twai_driver_install(&g,&t,&f)!=ESP_OK) return false;
    if (twai_start()!=ESP_OK) { transport_fault=twai_driver_uninstall()!=ESP_OK; return false; }
    taskENTER_CRITICAL(&s_mux);
    s_stats.listen_only=!active;
    s_stats.bitrate=rate;
    s_stats.state_text=active?"OBD-Leseabfrage":"Passiver Bitratenscan";
    taskEXIT_CRITICAL(&s_mux);
    return true;
}
static bool close_bus(void)
{
    /* Bus-off may already have stopped TX. Uninstall still must succeed. */
    twai_stop();
    bool ok=twai_driver_uninstall()==ESP_OK;
    taskENTER_CRITICAL(&s_mux);
    s_stats.listen_only=ok;
    transport_fault=!ok;
    s_stats.state_text=ok?"Gestoppt":"CAN-Treiberfehler";
    taskEXIT_CRITICAL(&s_mux);
    return ok;
}
static bool observe(mb_passive *p)
{
    twai_timing_config_t t;
    if (!scan_timing(p->rate,&t)) { p->status=MB_UNSUPPORTED; return true; }
    if (!open_bus(p->rate,false)) { p->status=MB_ERROR; return false; }
    int64_t end=esp_timer_get_time()+2500000;
    while (!cancelled && esp_timer_get_time()<end) {
        twai_message_t m;
        if (twai_receive(&m,pdMS_TO_TICKS(20))!=ESP_OK) continue;
        if (m.rtr || m.data_length_code>8) continue;
        cc_frame_t f={.id=m.identifier,.dlc=m.data_length_code,.flags=m.extd?CC_FRAME_FLAG_EXT:0};
        memcpy(f.data,m.data,f.dlc);
        mb_capture(p,&f);
    }
    twai_status_info_t st;
    bool have=twai_get_status_info(&st)==ESP_OK;
    if (have) {
        p->lost=st.rx_missed_count+st.rx_overrun_count;
        p->errors=st.bus_error_count+st.rx_error_counter;
    }
    p->status=cancelled?MB_ABORTED:!have||p->lost||p->errors?MB_ERROR:
        p->frames>=2?MB_OBSERVED:MB_SILENT;
    return close_bus();
}

typedef struct { mb_scan scan; bool active; } job;
static void diag_worker(void *arg)
{
    job *j=arg;
    mb_scan *s=&j->scan;
    uint32_t restore=s_stats.bitrate;
    if (!restore) restore=500000;
    bool restore_ok=passive_stop()==ESP_OK;
    int64_t start=esp_timer_get_time();
    if (!restore_ok) s->fault="CAN stop failed";
    if (!diag_store(s)) s->fault="Initial report storage failed";
    for (unsigned i=0;restore_ok && !s->fault && !cancelled && i<MB_RATES;i++) {
        progress=i+1; s->phase=i+1;
        if (!observe(&s->passive[i])) { restore_ok=false; s->fault="CAN driver error"; }
        s->duration_ms=(uint32_t)((esp_timer_get_time()-start)/1000);
        if (!diag_store(s)) s->fault="Internal storage write failed";
    }
    if (restore_ok && !s->fault && !cancelled && j->active) {
        progress=MB_RATES+1; s->phase=MB_RATES+1;
        s->active_rate=mb_select_rate(s);
        if (!s->active_rate) s->fault="No confirmed OBD bus parameters; passive results only";
        else if (!open_bus(s->active_rate,true)) { s->fault="OBD driver start failed"; restore_ok=!transport_fault; }
        else {
            interrogate(&s->obd);
            restore_ok=close_bus();
        }
    }
    s->aborted=cancelled;
    s->duration_ms=(uint32_t)((esp_timer_get_time()-start)/1000);
    if (!restore_ok || transport_fault || passive_start(restore)!=ESP_OK) {
        transport_fault=true; s->fault="CAN restart failed; disconnect and restart";
    }
    s->complete=true;
    progress=MB_RATES+2;
    diag_store(s);
    free(j);
    atomic_flag_clear(&owner);
    scanning=false;
    vTaskDelete(NULL);
}
bool diag_start(bool active,bool confirmed_w251)
{
    if (transport_fault || scanning || atomic_flag_test_and_set(&owner)) return false;
    unsigned id=diag_reserve();
    job *j=id?heap_caps_calloc(1,sizeof(*j),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT):NULL;
    cancelled=false; progress=0; scanning=true;
    if (j) {
        j->active=active; j->scan.confirmed_w251=confirmed_w251; j->scan.id=id;
        for (unsigned i=0;i<MB_RATES;i++) j->scan.passive[i].rate=mb_rates[i];
        int h,m,s,d,mo,y;
        if (cc_hal_get_time(&h,&m,&s,&d,&mo,&y)) cc_time_text(j->scan.timestamp,sizeof(j->scan.timestamp));
        if (xTaskCreatePinnedToCore(diag_worker,"mb_read",12288,j,6,NULL,0)==pdPASS) return true;
    }
    free(j); scanning=false; atomic_flag_clear(&owner); return false;
}
