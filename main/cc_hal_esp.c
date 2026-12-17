/* HAL-Implementierung für die echte Hardware (ToCa) */
#include "cc_hal.h"
#include <string.h>
#include <stdio.h>
#include "nvs.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_chip_info.h"
#include "esp_flash.h"
#include "esp_heap_caps.h"
#include "esp_idf_version.h"
#include "esp_clk_tree.h"
#include "lvgl.h"
#include "toca_bsp.h"
#include "cc_can.h"
#include "cc_storage.h"
#include "cc_console.h"

#define NVS_NS "carcanjar"
static volatile bool s_paused;

bool cc_hal_is_simulation(void) { return false; }

void cc_hal_get_sysinfo(cc_sysinfo_t *o)
{
    memset(o, 0, sizeof(*o));
    o->platform = "ESP32-S3 (ToCa)";
    esp_chip_info_t ci;
    esp_chip_info(&ci);
    snprintf(o->chip, sizeof(o->chip), "ESP32-S3 Rev %d.%d, %d Kerne", ci.revision / 100, ci.revision % 100, ci.cores);
    uint32_t hz = 0;
    esp_clk_tree_src_get_freq_hz(SOC_MOD_CLK_CPU, ESP_CLK_TREE_SRC_FREQ_PRECISION_CACHED, &hz);
    o->cpu_mhz = hz / 1000000;
    uint32_t fs = 0;
    esp_flash_get_size(NULL, &fs);
    o->flash_bytes = fs;
    o->psram_total = (uint32_t)heap_caps_get_total_size(MALLOC_CAP_SPIRAM);
    o->psram_free = (uint32_t)heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
    o->heap_free = (uint32_t)heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    o->heap_min_free = (uint32_t)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL);
    o->uptime_s = (uint32_t)(esp_timer_get_time() / 1000000);
    snprintf(o->idf_version, sizeof(o->idf_version), "%s", esp_get_idf_version());
    snprintf(o->lvgl_version, sizeof(o->lvgl_version), "%d.%d.%d", lv_version_major(), lv_version_minor(), lv_version_patch());
}

bool cc_hal_get_time(int *h, int *m, int *s, int *d, int *mo, int *y)
{
    /* RTC PCF85063A noch nicht eingebunden -> keine gültige Uhrzeit (V0.2) */
    (void)h; (void)m; (void)s; (void)d; (void)mo; (void)y;
    return false;
}

void cc_hal_settings_load(cc_settings_t *s)
{
    s->vehicle = -1;
    s->can_bitrate = 500000;
    s->backlight_on = true;
    s->debug_log = false;
    s->usb_can_stream = false;
    nvs_handle_t h;
    if (nvs_open(NVS_NS, NVS_READONLY, &h) != ESP_OK) {
        return;
    }
    int8_t v8;
    uint8_t u8;
    uint32_t u32;
    if (nvs_get_i8(h, "vehicle", &v8) == ESP_OK) s->vehicle = v8;
    if (nvs_get_u32(h, "bitrate", &u32) == ESP_OK && cc_can_bitrate_supported(u32)) s->can_bitrate = u32;
    if (nvs_get_u8(h, "backlight", &u8) == ESP_OK) s->backlight_on = u8;
    if (nvs_get_u8(h, "debug", &u8) == ESP_OK) s->debug_log = u8;
    if (nvs_get_u8(h, "usbstream", &u8) == ESP_OK) s->usb_can_stream = u8;
    nvs_close(h);
    if (s->vehicle >= CC_VEHICLE_COUNT) s->vehicle = -1;
}

void cc_hal_esp_apply_settings(const cc_settings_t *s)
{
    toca_bsp_backlight(s->backlight_on);
    esp_log_level_set("*", s->debug_log ? ESP_LOG_DEBUG : ESP_LOG_INFO);
    cc_console_set_stream(s->usb_can_stream);
}

bool cc_hal_settings_save(const cc_settings_t *s)
{
    nvs_handle_t h;
    if (nvs_open(NVS_NS, NVS_READWRITE, &h) != ESP_OK) {
        return false;
    }
    nvs_set_i8(h, "vehicle", (int8_t)s->vehicle);
    nvs_set_u32(h, "bitrate", s->can_bitrate);
    nvs_set_u8(h, "backlight", s->backlight_on);
    nvs_set_u8(h, "debug", s->debug_log);
    nvs_set_u8(h, "usbstream", s->usb_can_stream);
    esp_err_t e = nvs_commit(h);
    nvs_close(h);
    esp_log_level_set("*", s->debug_log ? ESP_LOG_DEBUG : ESP_LOG_INFO);
    cc_console_set_stream(s->usb_can_stream);
    return e == ESP_OK;
}

void cc_hal_backlight_set(bool on) { toca_bsp_backlight(on); }

bool cc_hal_can_start(uint32_t bitrate) { return cc_can_start(bitrate) == ESP_OK; }
void cc_hal_can_stop(void) { cc_can_stop(); }
void cc_hal_can_get_stats(cc_can_stats_t *out) { cc_can_get_stats(out); }
uint32_t cc_hal_can_get_table(cc_sniff_entry_t *out, uint32_t max) { return cc_can_copy_table(out, max); }
uint32_t cc_hal_can_get_recent(cc_frame_t *out, uint32_t max) { return cc_can_copy_recent(out, max); }
void cc_hal_can_reset_table(void) { cc_can_reset_table(); }
void cc_hal_can_set_paused(bool p) { s_paused = p; }
bool cc_hal_can_is_paused(void) { return s_paused; }

void cc_hal_sd_get_info(cc_sd_info_t *out) { cc_storage_get_info(out); }
bool cc_hal_sd_remount(void) { return cc_storage_remount(); }
bool cc_hal_log_start(void) { return cc_logger_start(); }
void cc_hal_log_stop(void) { cc_logger_stop(); }
void cc_hal_log_get_status(cc_log_status_t *out) { cc_logger_get_status(out); }
bool cc_hal_log_marker(const char *label) { return cc_logger_marker(label); }
int  cc_hal_log_list(char names[][32], uint64_t *sizes, int max) { return cc_logger_list(names, sizes, max); }
