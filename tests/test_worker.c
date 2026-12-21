/* Exercise the firmware worker with deterministic TWAI, time and flash. */
#include <assert.h>
#include <string.h>
#include "diagnosis.h"
#include "cc_hal.h"
enum {AUTO, SILENT, MANUAL, CANCEL, ERROR, OFF, NEGATIVE, DEADLINE, FAIL_SAVE, LATE};
static unsigned scenario, sent, restored, windows, wait_count;
static int64_t now;
static bool tx_mode;
static mb_scan saved_scan;
static cc_can_stats_t s_stats;
static int s_mux;
typedef int portMUX_TYPE,esp_err_t,twai_filter_config_t;
typedef struct {int brp,quanta_resolution_hz,tseg_1,tseg_2,sjw;} twai_timing_config_t;
typedef struct {int mode,rx_queue_len,tx_queue_len,alerts_enabled;} twai_general_config_t;
typedef struct {unsigned state,tx_failed_count,bus_error_count,rx_missed_count,rx_overrun_count,tx_error_counter,rx_error_counter;} twai_status_info_t;
typedef struct {uint32_t identifier;uint8_t data_length_code,extd,ss,rtr,data[8];} twai_message_t;
enum {ESP_OK,ESP_ERR_INVALID_STATE,TWAI_STATE_BUS_OFF,TWAI_STATE_RUNNING,
 TWAI_MODE_NORMAL,TWAI_MODE_LISTEN_ONLY,TWAI_ALERT_TX_SUCCESS,TWAI_ALERT_TX_FAILED,TWAI_ALERT_BUS_OFF,TWAI_ALERT_BUS_ERROR,TWAI_ALERT_NONE};
#define portMUX_INITIALIZER_UNLOCKED 0
#define taskENTER_CRITICAL(x) ((void)(x))
#define taskEXIT_CRITICAL(x) ((void)0)
#define pdMS_TO_TICKS(t) (t)
#define TWAI_GENERAL_CONFIG_DEFAULT(a,b,c) {.mode=(c)}
#define TWAI_FILTER_CONFIG_ACCEPT_ALL() 0
#define TWAI_TIMING_CONFIG_100KBITS() {0}
#define timing_for(r,t) true
#define heap_caps_calloc(a,b,c) calloc(a,b)
#define esp_timer_get_time() now
#define passive_start(rate) (restored=(rate),0)
#define passive_stop() 0
#define twai_driver_install(g,t,f) ((void)(t),(void)(f),tx_mode=(g)->mode==TWAI_MODE_NORMAL,0)
#define twai_start() 0
#define twai_stop() ((void)0)
#define twai_driver_uninstall() (windows+=!tx_mode,tx_mode=false,0)
#define twai_clear_receive_queue() ((void)0)
static int twai_read_alerts(uint32_t *p,int t){(void)t;*p=TWAI_ALERT_TX_SUCCESS;return 0;}
#define cc_hal_get_time(a,b,c,d,e,f) ((void)(a),(void)(b),(void)(c),(void)(d),(void)(e),(void)(f),false)
#define cc_time_text(...) ((void)0)
#define pdPASS 1
#define xTaskCreatePinnedToCore(fn,n,sz,arg,...) (fn(arg),pdPASS)
#define vTaskDelete(task) ((void)0)
unsigned diag_reserve(void){return 1;}
bool diag_store(const mb_scan *s){saved_scan=*s;return scenario!=FAIL_SAVE||!s->complete;}
static void vTaskDelay(unsigned ms) {
    diag_view v;diag_snapshot(&v);now+=ms*1000;
    if(v.paused){
        assert(v.elapsed_ms==35000);
        if(++wait_count==100)diag_choose_rate(scenario==MANUAL?500000:0);
    }
}
static int twai_get_status_info(twai_status_info_t *s) {
    *s=(twai_status_info_t){.state=TWAI_STATE_RUNNING};
    if(tx_mode&&sent&&scenario==OFF)s->state=TWAI_STATE_BUS_OFF;
    if(tx_mode&&sent&&scenario==ERROR)s->bus_error_count=1;
    return 0;
}
static int twai_transmit(const twai_message_t *m,int t) {
    (void)t;assert(tx_mode&&m->ss&&windows==14);
    if(sent<2){
        assert(m->identifier==(sent?0x18db33f1u:0x7dfu)&&m->extd==sent);
        assert(!memcmp(m->data,(uint8_t[]){2,1,0},3));
    }
    sent++;return 0;
}
static int twai_receive(twai_message_t *m,unsigned ms) {
    now+=ms*1000;
    if(tx_mode){
        if(scenario==CANCEL)diag_cancel();
        if(scenario==DEADLINE)now+=2000000000;
        if(scenario==NEGATIVE&&sent==1){
            *m=(twai_message_t){.identifier=0x7e8,.data_length_code=4,.data={3,0x7f,1,0x11}};return 0;
        }
        if(scenario==LATE&&sent==2){
            *m=(twai_message_t){.identifier=0x7e8,.data_length_code=7,.data={6,0x41,0,1,2,3,4}};return 0;
        }
    }else if(s_stats.bitrate==500000&&scenario!=SILENT&&scenario!=MANUAL){
        *m=(twai_message_t){.identifier=0x120+(now/20000)%2,.data_length_code=8};return 0;
    }
    return 1;
}
#include "../components/cc_can/diagnosis.inc"
int main(void){
    for(scenario=AUTO;scenario<=LATE;scenario++){
        sent=windows=wait_count=feeds=restored=0;now=1000;
        assert(diag_start(true)&&!diag_busy()&&restored&&feeds>100);
        assert(view.max_ms==diag_estimate(true,NULL));
        if(scenario==SILENT){assert(!sent&&saved_scan.decision==RATE_PASSIVE&&saved_scan.duration_ms==35000);continue;}
        assert(saved_scan.active_rate==500000&&sent);
        if(scenario==OFF||scenario==ERROR){
            assert(sent==1&&saved_scan.fault&&saved_scan.bus_off==(scenario==OFF));
            assert(windows==(scenario==OFF?14:15));
        }else if(scenario==CANCEL)assert(sent==1&&saved_scan.aborted);
        else if(scenario==DEADLINE)assert(sent==1&&saved_scan.fault);
        else if(scenario==FAIL_SAVE)assert(view.done<view.total);
        else {
            assert(saved_scan.complete&&view.done==view.total&&saved_scan.duration_ms<view.max_ms);
            assert(saved_scan.xxl.rows[0].status==(scenario==NEGATIVE?XXL_NEGATIVE:XXL_TIMEOUT));
            assert(saved_scan.xxl.rows[1].status==XXL_TIMEOUT);
            assert((saved_scan.decision==RATE_MANUAL)==(scenario==MANUAL));
        }
    }
    sent=0;assert(diag_start(false)&&!sent&&view.done==view.total);
}
