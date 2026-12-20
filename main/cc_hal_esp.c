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

#include "driver/i2c.h"
#include "toca_pins.h"
#include "esp_sntp.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdlib.h>
#include <time.h>
#include <sys/time.h>
#include <stdatomic.h>

static atomic_int source;
static const char *sources[]={"unbekannt","RTC","SNTP"};
static TaskHandle_t rtc_task;
static int decimal(uint8_t v)
{
    return (v&15)>9 || v>0x99 ? -1 : (v>>4)*10+(v&15);
}
static uint8_t bcd(int v) { return (v/10)*16+v%10; }
static bool rtc_read(uint8_t data[11])
{
    uint8_t reg=0;
    return i2c_master_write_read_device(TOCA_I2C_PORT,0x51,&reg,1,data,11,pdMS_TO_TICKS(100))==ESP_OK;
}
static time_t rtc_decode(uint8_t d[11])
{
    if ((d[0]&0x22) || (d[4]&128)) return 0;
    struct tm tm={.tm_year=100+decimal(d[10]),.tm_mon=decimal(d[9])-1,.tm_mday=decimal(d[7]),
                  .tm_hour=decimal(d[6]),.tm_min=decimal(d[5]),.tm_sec=decimal(d[4])};
    if (tm.tm_year<124 || tm.tm_mon<0 || tm.tm_mday<1 || tm.tm_hour<0 || tm.tm_min<0 || tm.tm_sec<0) return 0;
    struct tm original=tm;
    time_t t=mktime(&tm);
    if (t<=0 || tm.tm_year!=original.tm_year || tm.tm_mon!=original.tm_mon || tm.tm_mday!=original.tm_mday ||
        tm.tm_hour!=original.tm_hour || tm.tm_min!=original.tm_min || tm.tm_sec!=original.tm_sec) return 0;
    return t;
}

static void rtc_update(void *arg)
{
    for (;;) {
        ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
        uint8_t old[11],check[11];
        time_t now=time(NULL);
        struct tm u;
        if (!gmtime_r(&now,&u) || u.tm_year<124 || u.tm_year>199 ||
            !rtc_read(old) || (old[0]&0x22)) continue;
        uint8_t data[]={4,bcd(u.tm_sec),bcd(u.tm_min),bcd(u.tm_hour),bcd(u.tm_mday),
                        bcd(u.tm_wday),bcd(u.tm_mon+1),bcd(u.tm_year-100)};
        if (i2c_master_write_to_device(TOCA_I2C_PORT,0x51,data,sizeof data,pdMS_TO_TICKS(100))!=ESP_OK ||
            !rtc_read(check) || memcmp(check+4,data+1,7))
            ESP_LOGW("rtc","RTC-Schreiben nicht bestätigt");
    }
}
static void synced(struct timeval *tv)
{
    if (tv->tv_sec<1704067200) return;
    source=2;
    if (rtc_task) xTaskNotifyGive(rtc_task);
}
void cc_clock_init(void)
{
    uint8_t data[11];
    setenv("TZ","UTC0",1);
    tzset();
    if (rtc_read(data)) {
        struct timeval tv={.tv_sec=rtc_decode(data)};
        if (tv.tv_sec && !settimeofday(&tv,NULL)) source=1;
    }
    setenv("TZ","CET-1CEST,M3.5.0/2,M10.5.0/3",1);
    tzset();
    xTaskCreate(rtc_update,"rtc",4096,NULL,2,&rtc_task);
}
void cc_clock_online(void)
{
    if (esp_sntp_enabled()) esp_sntp_stop();
    esp_sntp_setoperatingmode(ESP_SNTP_OPMODE_POLL);
    esp_sntp_setservername(0,"pool.ntp.org");
    esp_sntp_set_time_sync_notification_cb(synced);
    esp_sntp_init();
}
bool cc_hal_get_time(int *h,int *m,int *s,int *d,int *mo,int *y)
{
    time_t now=time(NULL);
    struct tm t;
    if (!source || !localtime_r(&now,&t)) return false;
    *h=t.tm_hour; *m=t.tm_min; *s=t.tm_sec; *d=t.tm_mday; *mo=t.tm_mon+1; *y=t.tm_year+1900;
    return true;
}
void cc_time_text(char *dst,size_t cap)
{
    int h,m,s,d,mo,y;
    if (cc_hal_get_time(&h,&m,&s,&d,&mo,&y))
        snprintf(dst,cap,"%02d.%02d.%04d %02d:%02d:%02d (%s, Berlin)",d,mo,y,h,m,s,sources[source]);
    else snprintf(dst,cap,"--.--.---- --:-- (Quelle unbekannt)");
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
