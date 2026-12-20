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
    if (state == OFF) return;
    generation++;
    if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        state = CHECKING;
        xTaskNotifyGive(worker);
    } else {
        state = FAILED;
    }
}

static void probe(void *arg)
{
    for (;;) {
        ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(60000));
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
        if (generation == seq) atomic_compare_exchange_strong(&state, &previous, ok ? ONLINE : LOCAL);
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
    if (esp_netif_init() || esp_event_loop_create_default() ||
        !esp_netif_create_default_wifi_sta() || esp_wifi_init(&cfg) ||
        esp_wifi_set_storage(WIFI_STORAGE_RAM) || esp_wifi_set_mode(WIFI_MODE_STA) ||
        xTaskCreate(probe, "net_test", 6144, NULL, 2, &worker) != pdPASS ||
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
    if (initialized) esp_wifi_stop();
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
    if (esp_wifi_set_config(WIFI_IF_STA, &cfg) || esp_wifi_start() || esp_wifi_connect()) {
        wifi_off();
        return false;
    }
    return true;
}
#endif
