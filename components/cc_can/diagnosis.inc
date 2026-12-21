/* Private to cc_can.c: the only active session owns TWAI exclusively. */
#include "obd.h"
#include <stdatomic.h>
#include "diagnosis.h"
#include "cc_hal.h"
#include <stdlib.h>
#include "esp_task_wdt.h"
static atomic_flag owner = ATOMIC_FLAG_INIT;
static atomic_bool scanning;
static atomic_bool cancelled;
static atomic_uint choice;
void diag_choose_rate(uint32_t rate) {
    if(rate==250000||rate==500000||rate==0)atomic_store(&choice,rate);
}
static atomic_uint progress;
static atomic_bool transport_fault;
static portMUX_TYPE view_mux=portMUX_INITIALIZER_UNLOCKED;
static diag_view view;
static int64_t begun,deadline;
static bool watched;
static bool alive(void) {
    if(watched) esp_task_wdt_reset();
    return !cancelled && esp_timer_get_time()<deadline;
}
uint32_t diag_estimate(bool active,unsigned *requests) {
    unsigned n=active?10+2*xxl_ref_count+768:0;
    if(requests)*requests=n+(active?XXL_DETAIL_COUNT:0);
    return xxl_estimate(n,active);
}
void diag_snapshot(diag_view *v) {
    taskENTER_CRITICAL(&view_mux);
    *v=view;
    if(scanning&&begun&&!v->paused) v->elapsed_ms=(uint32_t)((esp_timer_get_time()-begun)/1000);
    taskEXIT_CRITICAL(&view_mux);
    v->remaining_ms=v->elapsed_ms<v->max_ms?v->max_ms-v->elapsed_ms:0;
}
static void view_step(unsigned phase,uint32_t rate,const xxl_row *r) {
    taskENTER_CRITICAL(&view_mux);
    view.phase=phase;view.rate=rate;
    view.tx=r?r->tx:0;view.rx=r?r->rx:0;view.extended=r?r->extended:false;view.protocol=r?r->protocol:0;
    taskEXIT_CRITICAL(&view_mux);
}
static void view_count(const xxl_row *r) {
    taskENTER_CRITICAL(&view_mux);
    view.done++;
    if(r) {
        if(r->status==XXL_POSITIVE)view.positive++;
        else if(r->status==XXL_NEGATIVE)view.negative++;
        else if(r->status==XXL_TIMEOUT||r->status==XXL_PENDING_TIMEOUT)view.timeouts++;
        else if(!r->sent)view.skipped++;
    }
    taskEXIT_CRITICAL(&view_mux);
}
static void view_frame(const twai_message_t *m) {
    taskENTER_CRITICAL(&view_mux);
    view.live_id=m->identifier;view.live_ext=m->extd;view.dlc=m->data_length_code>8?8:m->data_length_code;
    memcpy(view.bytes,m->data,view.dlc);view.frames++;
    taskEXIT_CRITICAL(&view_mux);
}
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
    if (!alive() || !healthy()) return false;
    twai_message_t msg = {.identifier=0x7df, .data_length_code=8};
    msg.ss = 1;
    if (responder) {
        if (responder < 0x7e8 || responder > 0x7ef) return false;
        msg.identifier = responder - 8;
        msg.data[0] = 0x30;
        msg.data[2] = 5;
    } else if (!obd_request(q,msg.data)) return false;
    uint32_t flags = 0;
    twai_read_alerts(&flags,0);
    return twai_transmit(&msg,0)==ESP_OK &&
           twai_read_alerts(&flags,pdMS_TO_TICKS(100))==ESP_OK &&
           flags == TWAI_ALERT_TX_SUCCESS && healthy();
}

static void interrogate(obd_scan *scan)
{
    for (unsigned q=0; q<QUERIES; q++) {
        if(q) view_count(NULL);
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
        if (!alive()) return;
        twai_clear_receive_queue();
        if (!send_read(q,0)) {
            scan->fault="CAN-Sendefehler oder kein ACK. Verbindung prüfen.";
            return;
        }
        scan->attempted=q+1;
        scan->sent_mask|=1u<<q;
        int64_t start=esp_timer_get_time(), end=start+550000;
        while (esp_timer_get_time()<end && alive()) {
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
            view_frame(&m);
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

    if (twai_driver_install(&g,&t,&f)!=ESP_OK) return false;
    if (twai_start()!=ESP_OK) { transport_fault=twai_driver_uninstall()!=ESP_OK; return false; }
    taskENTER_CRITICAL(&s_mux);
    s_stats.listen_only=!active;
    s_stats.bitrate=rate;
    s_stats.state_text=active?"XXL-Leseabfrage":"Passiver Bitratenscan";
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
static void window_stats(const mb_passive *p) {
    taskENTER_CRITICAL(&view_mux);
    view.window=p->windows+1;
    view.valid=p->window_frames[p->windows];
    view.ids=p->window_ids[p->windows];
    view.errors=p->errors+p->lost;
    taskEXIT_CRITICAL(&view_mux);
}
static bool observe(mb_passive *p)
{
    twai_timing_config_t t;
    if (!scan_timing(p->rate,&t)) { p->status=MB_UNSUPPORTED; return true; }
    if (!open_bus(p->rate,false)) { p->status=MB_ERROR; return false; }
    window_stats(p);
    int64_t end=esp_timer_get_time()+MB_WINDOW_MS*1000;
    while (alive() && esp_timer_get_time()<end) {
        twai_message_t m;
        if (twai_receive(&m,pdMS_TO_TICKS(20))!=ESP_OK) continue;
        if (m.rtr || m.data_length_code>8) continue;
        cc_frame_t f={.id=m.identifier,.dlc=m.data_length_code,.flags=m.extd?CC_FRAME_FLAG_EXT:0};
        memcpy(f.data,m.data,f.dlc);
        mb_capture(p,&f);window_stats(p);
        view_frame(&m);
    }
    twai_status_info_t st;
    bool have=twai_get_status_info(&st)==ESP_OK && st.state==TWAI_STATE_RUNNING;
    if (have) {
        p->lost+=st.rx_missed_count+st.rx_overrun_count;
        p->errors+=st.bus_error_count+st.rx_error_counter;
    } else p->errors++;
    window_stats(p);
    if(!alive())p->status=MB_ABORTED;
    else {
        p->windows++;
        p->status=p->lost||p->errors||p->overflow?MB_ERROR:p->frames?MB_OBSERVED:MB_SILENT;
    }
    return close_bus();
}

static bool transmit(uint32_t id,bool ext,const uint8_t *d,int64_t end) {
    if(!alive()||!healthy()||esp_timer_get_time()+100000>end)return false;
    twai_message_t m={.identifier=id,.data_length_code=8,.extd=ext,.ss=1};
    memcpy(m.data,d,8);
    uint32_t alerts=0;
    /* Discard stale alerts while still validating status. */
    twai_read_alerts(&alerts,0);
    return twai_transmit(&m,0)==ESP_OK&&twai_read_alerts(&alerts,pdMS_TO_TICKS(100))==ESP_OK&&alerts==TWAI_ALERT_TX_SUCCESS&&healthy();
}
static bool collision(const mb_scan *s,const xxl_row *r) {
    for(unsigned i=0;i<MB_RATES;i++){
        const mb_passive *p=&s->passive[i];
        if(p->rate!=s->active_rate)continue;
        if(p->overflow) return true;
        for(unsigned j=0;j<p->n;j++)if(p->ids[j].id==r->tx&&!!(p->ids[j].flags&CC_FRAME_FLAG_EXT)==!!r->extended)return true;
    }
    return false;
}
static void manual_prompt(mb_scan *s) {
    int64_t start=esp_timer_get_time();
    atomic_store(&choice,UINT32_MAX);
    taskENTER_CRITICAL(&view_mux);
    view.elapsed_ms=(uint32_t)((start-begun)/1000);
    view.paused=true;
    taskEXIT_CRITICAL(&view_mux);
    while(!cancelled&&atomic_load(&choice)==UINT32_MAX){
        if(watched)esp_task_wdt_reset();
        vTaskDelay(pdMS_TO_TICKS(50));
    }
    int64_t pause=esp_timer_get_time()-start;
    taskENTER_CRITICAL(&view_mux);
    begun+=pause;deadline+=pause;view.paused=false;
    taskEXIT_CRITICAL(&view_mux);
    if(cancelled)return;
    s->manual_rate=atomic_load(&choice);
    if(s->manual_rate)mb_select_rate(s);
    else s->decision=RATE_PASSIVE;
}
static void active_fault(mb_scan *s) {
    twai_status_info_t st;
    if(twai_get_status_info(&st)==ESP_OK){
        s->bus_off=st.state==TWAI_STATE_BUS_OFF;
        s->active_errors+=st.bus_error_count;
    }
    s->fault=s->bus_off?"Bus-Off - Scan gestoppt":"Busfehler - TX gestoppt";
}
static bool receive_id(const xxl_row *r,const twai_message_t *m) {
    if(m->rtr||m->extd!=r->extended||m->data_length_code>8)return false;
    if(!r->functional)return m->identifier==r->rx;
    return r->extended?(m->identifier&0x1fffff00u)==0x18daf100u&&!xxl_is_reserved(m->identifier&255):m->identifier>=0x7e8&&m->identifier<=0x7ef;
}
static bool probe(mb_scan *s,xxl_row *row) {
    xxl_plan *p=&s->xxl;
    uint8_t req[8],fc[8]={0x30,0,5};
    if(row->status==XXL_RESERVED)return true;
    if(!xxl_request(row,req)){row->status=XXL_UNSUPPORTED;return true;}
    if(collision(s,row)){row->status=XXL_COLLISION;return true;}
    xxl_reply reply={0};
    unsigned group=row->extended?1:0;
    xxl_reply replies[XXL_FUNC_MAX]={0};
    twai_clear_receive_queue();
    int64_t start=esp_timer_get_time(),end=start+(XXL_STEP_MS-50)*1000;
    if(end>deadline)end=deadline;
    if(!transmit(row->tx,row->extended,req,end)){row->status=XXL_BUS_ERROR;return false;}
    row->sent=true;
    bool ok=true;
    while(alive()&&esp_timer_get_time()<end){
        if(!healthy()){ok=false;break;}
        twai_message_t m;
        if(twai_receive(&m,pdMS_TO_TICKS(10))!=ESP_OK)continue;
        view_frame(&m);
        if(!receive_id(row,&m))continue;
        if(row->functional){
            unsigned i=0;while(i<p->func_n[group]&&p->functional[group][i].rx!=m.identifier)i++;
            if(i==XXL_FUNC_MAX){p->truncated=true;continue;}
            if(i==p->func_n[group]){
                p->func_n[group]++;
                p->functional[group][i]=*row;
                p->functional[group][i].rx=m.identifier;
            }
            xxl_feed(&replies[i],row,m.data,m.data_length_code,(unsigned)((esp_timer_get_time()-start)/1000));
        }else{
            if(xxl_feed(&reply,row,m.data,m.data_length_code,(unsigned)((esp_timer_get_time()-start)/1000))&&
               !transmit(row->tx,row->extended,fc,end)){ok=false;break;}
            if(reply.status==XXL_POSITIVE||reply.status==XXL_NEGATIVE||reply.status==XXL_INVALID)break;
        }
    }
    if(row->functional){
        row->status=XXL_TIMEOUT;
        for(unsigned i=0;i<p->func_n[group];i++){
            xxl_finish(p,&p->functional[group][i],&replies[i]);
            if(p->functional[group][i].status==XXL_POSITIVE)row->status=XXL_POSITIVE;
            else if(row->status!=XXL_POSITIVE&&p->functional[group][i].status==XXL_NEGATIVE)row->status=XXL_NEGATIVE;
        }
    }else xxl_finish(p,row,&reply);
    if(!ok)row->status=XXL_BUS_ERROR;
    else if(cancelled)row->status=XXL_ABORTED;
    /* Guard against delayed responses crossing between adjacent requests. */
    vTaskDelay(pdMS_TO_TICKS(50));
    return ok;
}
typedef struct { mb_scan scan; bool active; } job;
static bool save_checkpoint(mb_scan *s) {
    s->duration_ms=(uint32_t)((esp_timer_get_time()-begun)/1000);
    if(watched)esp_task_wdt_reset();
    bool ok=diag_store(s);
    if(watched)esp_task_wdt_reset();
    if(!ok)s->fault="Internal storage write failed";
    return ok;
}
static void diag_worker(void *arg) {
    job *j=arg;mb_scan *s=&j->scan;
    uint32_t restore=s_stats.bitrate?s_stats.bitrate:500000;
    taskENTER_CRITICAL(&view_mux);
    begun=esp_timer_get_time();deadline=begun+(int64_t)view.max_ms*1000;
    taskEXIT_CRITICAL(&view_mux);
    watched=esp_task_wdt_add(NULL)==ESP_OK;
    bool restore_ok=passive_stop()==ESP_OK;
    if(!restore_ok)s->fault="CAN stop failed";
    save_checkpoint(s);
    for(unsigned i=0;restore_ok&&!s->fault&&alive()&&i<MB_RATES;i++){
        progress=i+1;s->phase=i+1;view_step(1,s->passive[i].rate,NULL);
        mb_passive *p=&s->passive[i];
        for(unsigned w=0;w<MB_WINDOWS&&alive();w++){
            if(!observe(p)){restore_ok=!transport_fault;s->fault="CAN driver error";break;}
            if(p->status==MB_ABORTED)break;
            view_count(NULL);
        }
        save_checkpoint(s);
    }
    if(restore_ok&&!s->fault&&alive()){
        mb_select_rate(s);
        if(j->active&&s->decision==RATE_SILENT)manual_prompt(s);
        taskENTER_CRITICAL(&view_mux);view.decision=s->decision;taskEXIT_CRITICAL(&view_mux);
    }
    if(j->active&&restore_ok&&!s->fault&&alive()){
        s->active_rate=s->selected_rate;
        if(!s->active_rate){
            for(unsigned i=0;i<s->xxl.n;i++){
                xxl_row *r=&s->xxl.rows[i];if(r->status==XXL_NOT_TESTED)r->status=XXL_NO_RATE;
                s->xxl.done++;view_count(r);
            }
            if(s->decision==RATE_PASSIVE){
                for(unsigned q=0;q<XXL_DETAIL_COUNT;q++)view_count(NULL);
            }else s->fault=s->decision==RATE_ERROR?"CAN-Messfehler":"Bitrate nicht eindeutig oder ungeeignet";
        }else if(!open_bus(s->active_rate,true)){s->fault="Diagnostic driver start failed";restore_ok=!transport_fault;}
        else {
            bool opened=true;
            for(unsigned i=0;i<s->xxl.n&&alive()&&!s->fault;i++){
                xxl_row *r=&s->xxl.rows[i];view_step(2,s->active_rate,r);
                if(!probe(s,r)||!healthy()){
                    if(cancelled){r->status=XXL_ABORTED;break;}
                    r->status=XXL_BUS_ERROR;
                    /* Never continue active traffic after a bus error. Reobserve
                       passively, store the fault and leave all remaining probes untested. */
                    active_fault(s);
                }
                s->xxl.done++;view_count(r);
                if(i==1){
                    taskENTER_CRITICAL(&view_mux);
                    view.no_obd=s->xxl.rows[0].status==XXL_TIMEOUT&&r->status==XXL_TIMEOUT;
                    taskEXIT_CRITICAL(&view_mux);
                }
                if((i+1)%XXL_BATCH==0&&!s->fault){
                    restore_ok=close_bus();opened=false;
                    if(!restore_ok){s->fault="CAN stop failed before checkpoint";break;}
                    if(!save_checkpoint(s)||!alive())break;
                    if(!open_bus(s->active_rate,true)){s->fault="CAN restart after checkpoint failed";break;}
                    opened=true;
                }
            }
            if(opened&&alive()&&!s->fault&&s->xxl.rows[0].status==XXL_POSITIVE){
                xxl_row detail={.tx=0x7df,.protocol=XXL_OBD};
                view_step(3,s->active_rate,&detail);
                interrogate(&s->obd);
                view_count(NULL);
                if(!cancelled&&(s->obd.fault||!healthy()))active_fault(s);
            }else if(!s->fault&&alive()){
                for(unsigned q=0;q<XXL_DETAIL_COUNT;q++)view_count(NULL);
            }
            if(opened)restore_ok=close_bus();
            if(s->fault&&!s->bus_off&&restore_ok&&!cancelled&&esp_timer_get_time()<deadline){
                mb_passive *recheck=heap_caps_calloc(1,sizeof(*recheck),MALLOC_CAP_8BIT|MALLOC_CAP_SPIRAM);
                if(recheck){recheck->rate=s->active_rate;view_step(1,recheck->rate,NULL);restore_ok=observe(recheck);free(recheck);}
            }
        }
    }
    s->aborted=cancelled;
    if(!s->aborted&&esp_timer_get_time()>=deadline)s->fault="Global scan deadline reached";
    if(s->selected_rate)restore=s->selected_rate;
    if(!restore_ok||transport_fault||passive_start(restore)!=ESP_OK){transport_fault=true;s->fault="CAN restart failed; disconnect and restart";}
    s->complete=!s->aborted&&!s->fault;
    view_step(4,restore,NULL);
    bool stored=save_checkpoint(s);
    taskENTER_CRITICAL(&view_mux);view.failure=cancelled?"Abgebrochen":s->fault;view.elapsed_ms=s->duration_ms;taskEXIT_CRITICAL(&view_mux);
    if(stored&&s->complete)view_count(NULL);
    if(watched)esp_task_wdt_delete(NULL);
    watched=false;progress=MB_RATES+2;
    free(j);atomic_flag_clear(&owner);scanning=false;vTaskDelete(NULL);
}
bool diag_start(bool active) {
    if(transport_fault||scanning||atomic_flag_test_and_set(&owner))return false;
    unsigned id=diag_reserve();
    job *j=id?heap_caps_calloc(1,sizeof(*j),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT):NULL;
    cancelled=false;progress=0;begun=0;
    if(j){
        j->active=active;j->scan.id=id;
        xxl_init(&j->scan.xxl,active);
        taskENTER_CRITICAL(&view_mux);
        memset(&view,0,sizeof view);view.max_ms=xxl_budget(&j->scan.xxl);
        view.total=MB_RATES*MB_WINDOWS+j->scan.xxl.n+(active?XXL_DETAIL_COUNT:0)+1;
        taskEXIT_CRITICAL(&view_mux);
        for(unsigned i=0;i<MB_RATES;i++)j->scan.passive[i].rate=mb_rates[i];
        int h,m,s,d,mo,y;
        if(cc_hal_get_time(&h,&m,&s,&d,&mo,&y))cc_time_text(j->scan.timestamp,sizeof(j->scan.timestamp));
        scanning=true;
        if(xTaskCreatePinnedToCore(diag_worker,"mb_read",16384,j,6,NULL,0)==pdPASS)return true;
    }
    free(j);scanning=false;atomic_flag_clear(&owner);return false;
}
