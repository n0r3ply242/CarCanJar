/* Private to cc_can.c: the only active session owns TWAI exclusively. */
#include "obd.h"
#include <stdatomic.h>
#include "diagnosis.h"
static atomic_flag owner = ATOMIC_FLAG_INIT;
static atomic_bool scanning;
static atomic_bool cancelled;

esp_err_t cc_can_start(uint32_t rate)
{
    if (atomic_flag_test_and_set(&owner)) return ESP_ERR_INVALID_STATE;
    esp_err_t err = passive_start(rate);
    atomic_flag_clear(&owner);
    return err;
}

esp_err_t cc_can_stop(void)
{
    if (atomic_flag_test_and_set(&owner)) return ESP_ERR_INVALID_STATE;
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
        if (q==TEMP) {
            bool freeze = false;
            for (int i=0;i<8;i++) {
                obd_reply *r=&scan->replies[FREEZE][i];
                if (obd_valid(r,FREEZE) && (r->bytes[3] || r->bytes[4])) freeze=true;
            }
            if (!freeze) break;
        }
        if (cancelled) return;
        if (!send_read(q,0)) {
            scan->fault="CAN-Sendefehler oder kein ACK. Verbindung prüfen.";
            return;
        }
        scan->attempted=q+1;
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

static void run_scan(obd_scan *scan)
{
    if (!s_running || s_stats.bitrate!=500000 || passive_stop()!=ESP_OK) {
        scan->fault="Passiven CAN mit 500 kbit/s starten";
        return;
    }
    twai_general_config_t g=TWAI_GENERAL_CONFIG_DEFAULT(TOCA_CAN_TX,TOCA_CAN_RX,TWAI_MODE_NORMAL);
    g.rx_queue_len=64;
    g.tx_queue_len=0;
    g.alerts_enabled=TWAI_ALERT_TX_SUCCESS|TWAI_ALERT_TX_FAILED|TWAI_ALERT_BUS_OFF|TWAI_ALERT_BUS_ERROR;
#if CONFIG_TWAI_ISR_IN_IRAM
    g.intr_flags=ESP_INTR_FLAG_IRAM;
#endif
    twai_timing_config_t t=TWAI_TIMING_CONFIG_500KBITS();
    twai_filter_config_t f={.acceptance_code=(0x7e8u<<21),.acceptance_mask=~(0x7f8u<<21),.single_filter=true};
    scan->fault="Diagnosetreiber nicht gestartet";
    if (twai_driver_install(&g,&t,&f)==ESP_OK) {
        if (twai_start()==ESP_OK) {
            scan->fault=NULL;
            taskENTER_CRITICAL(&s_mux);
            s_stats.listen_only=false;
            s_stats.state_text="OBD-Leseabfrage";
            taskEXIT_CRITICAL(&s_mux);
            interrogate(scan);
            if (cancelled) scan->fault="Vom Bediener abgebrochen";
            twai_stop();
        }
        if (twai_driver_uninstall()!=ESP_OK) {
            scan->fault="CAN-Treiberfehler. Gerät trennen und neu starten!";
            return;
        }
    }
    if (passive_start(500000)!=ESP_OK) scan->fault="Passiver Neustart fehlgeschlagen. Gerät neu starten!";
}

static void diag_worker(void *arg)
{
    obd_scan *scan=arg;
    run_scan(scan);
    diag_store(scan);
    free(scan);
    atomic_flag_clear(&owner);
    scanning=false;
    vTaskDelete(NULL);
}

bool diag_start(void)
{
    if (scanning || atomic_flag_test_and_set(&owner)) return false;
    obd_scan *scan=heap_caps_calloc(1,sizeof(*scan),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
    cancelled=false;
    scanning=true;
    if (scan && xTaskCreatePinnedToCore(diag_worker,"obd_read",10240,scan,6,NULL,0)==pdPASS) return true;
    free(scan);
    scanning=false;
    atomic_flag_clear(&owner);
    return false;
}
