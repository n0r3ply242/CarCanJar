#ifdef ESP_PLATFORM
#include "cc_ui_priv.h"
#include "esp_wifi.h"
#include "esp_wifi_default.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_http_client.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdatomic.h>
#include <string.h>
#include "nvs.h"
#include "esp_log.h"

typedef struct { char ssid[33],pass[64]; } profile;
typedef struct { profile slots[4]; } profiles;
static profiles saved;

static atomic_bool searching;
static atomic_bool results;
static bool enabled;
static wifi_ap_record_t aps[16];

static bool persist(const profiles *next)
{
    nvs_handle_t n;
    if (nvs_open("toca_net",NVS_READWRITE,&n)!=ESP_OK) return false;
    profiles old={0},check;
    size_t size=sizeof old;
    esp_err_t err=nvs_get_blob(n,"profiles",&old,&size);
    bool ok=err==ESP_ERR_NVS_NOT_FOUND || (err==ESP_OK && size==sizeof old);
    size=sizeof check;
    ok=ok && !nvs_set_blob(n,"profiles",next,sizeof *next) && !nvs_commit(n) &&
        !nvs_get_blob(n,"profiles",&check,&size) && size==sizeof check && !memcmp(&check,next,size);
    if (!ok && err==ESP_OK && !nvs_set_blob(n,"profiles",&old,sizeof old) && !nvs_commit(n)) {
        size=sizeof check;
        if (nvs_get_blob(n,"profiles",&check,&size) || memcmp(&check,&old,sizeof old))
            ESP_LOGE("net","NVS-Wiederherstellung fehlgeschlagen");
    }
    nvs_close(n);
    if (ok) saved=*next;
    return ok;
}

enum { OFF, JOIN, CHECKING, LOCAL, ONLINE, FAILED };
static atomic_int state;
static atomic_uint generation;
static TaskHandle_t worker;
static bool initialized;

const char *wifi_status(void)
{
    static const char *names[] = {"WLAN aus", "Verbinde", "IP / Test", "Nur IP", "Internet", "Getrennt"};
    return names[atomic_load(&state)];
}

static void event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    if (base==WIFI_EVENT && id==WIFI_EVENT_SCAN_DONE) {
        results=true;
        return;
    }
    if (state == OFF) return;
    generation++;
    if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        state = CHECKING;
        xTaskNotifyGive(worker);
    } else {
        state = FAILED;
        xTaskNotifyGive(worker);
    }
}

static void probe(void *arg)
{
    unsigned waits=0;
    for (;;) {
        ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(state==FAILED ? 12000 : 60000));
        if (state==FAILED && !searching) {
            vTaskDelay(pdMS_TO_TICKS(3000));
            int failed=FAILED;
            if (!searching && atomic_compare_exchange_strong(&state,&failed,JOIN)) {
                if (esp_wifi_connect()!=ESP_OK) state=FAILED;
            }
            continue;
        }
        if (state==JOIN && ++waits>1) { waits=0; esp_wifi_disconnect(); }
        if (state!=JOIN) waits=0;
        unsigned seq = generation;
        int previous = state;
        if (previous != CHECKING && previous != ONLINE && previous != LOCAL) continue;
        esp_http_client_config_t cfg = {
            .url = "http://connectivitycheck.gstatic.com/generate_204",
            .disable_auto_redirect = true, .timeout_ms = 4500
        };
        esp_http_client_handle_t h = esp_http_client_init(&cfg);
        bool ok = h && esp_http_client_perform(h) == ESP_OK &&
                  esp_http_client_get_status_code(h) == 204;
        if (h) esp_http_client_cleanup(h);
        if (generation==seq && atomic_compare_exchange_strong(&state,&previous,ok ? ONLINE : LOCAL)
            && ok && previous!=ONLINE) cc_clock_online();
    }
}

static bool setup(void)
{
    if (initialized) return true;
    static bool attempted;
    if (attempted) return false;
    attempted = true;
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    cfg.nvs_enable = 0;
    esp_log_level_set("wifi",ESP_LOG_WARN);
    if (esp_netif_init() || esp_event_loop_create_default() ||
        !esp_netif_create_default_wifi_sta() || esp_wifi_init(&cfg) ||
        esp_wifi_set_storage(WIFI_STORAGE_RAM) || esp_wifi_set_mode(WIFI_MODE_STA) ||
        xTaskCreate(probe, "net_test", 6144, NULL, 2, &worker) != pdPASS ||
        esp_event_handler_register(WIFI_EVENT,WIFI_EVENT_SCAN_DONE,event,NULL) ||
        esp_event_handler_register(WIFI_EVENT, WIFI_EVENT_STA_DISCONNECTED, event, NULL) ||
        esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, event, NULL) ||
        esp_event_handler_register(IP_EVENT, IP_EVENT_STA_LOST_IP, event, NULL)) return false;
    initialized = true;
    return true;
}

void wifi_off(void)
{
    state = OFF;
    generation++;
    if (initialized && enabled) esp_wifi_stop();
    enabled=false;
    searching=false;
    results=false;
}

bool wifi_join(const char *ssid, const char *pass)
{
    size_t n = strlen(ssid), p = strlen(pass);
    if (!n || n > 32 || p < 8 || p > 63 || !setup()) return false;
    wifi_off();
    wifi_config_t cfg = {0};
    memcpy(cfg.sta.ssid, ssid, n);
    memcpy(cfg.sta.password, pass, p);
    cfg.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
    cfg.sta.pmf_cfg.capable = true;
    state = JOIN;
    enabled=true;
    if (esp_wifi_set_config(WIFI_IF_STA, &cfg) || esp_wifi_start() || esp_wifi_connect()) {
        wifi_off();
        return false;
    }
    profiles next={0};
    strcpy(next.slots[0].ssid,ssid);
    strcpy(next.slots[0].pass,pass);
    for (unsigned i=0,k=1;i<4 && k<4;i++)
        if (strcmp(ssid,saved.slots[i].ssid)) next.slots[k++]=saved.slots[i];
    if (!memcmp(&saved,&next,sizeof next) || persist(&next)) return true;
    wifi_off();
    return false;
}

const char *wifi_known(unsigned i) { return i<4?saved.slots[i].ssid:""; }
bool wifi_recall(unsigned i)
{
    return i<4 && wifi_join(saved.slots[i].ssid,saved.slots[i].pass);
}
bool wifi_forget(unsigned i)
{
    if (i>=4) return false;
    profiles next=saved;
    for (unsigned j=i;j<3;j++) next.slots[j]=saved.slots[j+1];
    memset(&next.slots[3],0,sizeof(profile));
    if (!persist(&next)) return false;
    if (!i) wifi_off();
    return true;
}
void wifi_restore(void)
{
    nvs_handle_t n;
    if (nvs_open("toca_net",NVS_READONLY,&n)) return;
    size_t size=sizeof saved;
    if (nvs_get_blob(n,"profiles",&saved,&size) || size!=sizeof saved) memset(&saved,0,sizeof saved);
    nvs_close(n);
    for (unsigned i=0;i<4;i++) {
        saved.slots[i].ssid[32]=0;
        saved.slots[i].pass[63]=0;
    }
    if (saved.slots[0].ssid[0]) wifi_recall(0);
}
bool wifi_search(void)
{
    if (!setup() || searching || state==JOIN) return false;
    if (!enabled && esp_wifi_start()) return false;
    enabled=true;
    searching=true;
    results=false;
    if (esp_wifi_scan_start(NULL,false)) searching=false;
    return searching;
}
int wifi_collect(void)
{
    if (!searching) return -2;
    if (!results) return -1;
    uint16_t count=16;
    esp_err_t err=esp_wifi_scan_get_ap_records(&count,aps);
    results=false;
    searching=false;
    return err ? 0 : count;
}
const char *wifi_found(unsigned i,int *db)
{
    *db=aps[i].rssi;
    return (const char *)aps[i].ssid;
}
#endif
