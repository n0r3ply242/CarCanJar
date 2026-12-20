/*
 * CarCanJar V0.1.0 – Firmware-Einstieg (Hardware "ToCa").
 *
 * Core 0: CAN-Empfang (hohe Priorität), SD-Logger, USB-Konsole
 * Core 1: LVGL/Anzeige
 */
#include "esp_log.h"
#include "nvs_flash.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "toca_bsp.h"
#include "cc_lvgl_port.h"
#include "cc_can.h"
#include "cc_storage.h"
#include "cc_console.h"
#include "cc_hal.h"
#include "cc_ui.h"
#include "cc_version.h"

static const char *TAG = "main";

void cc_hal_esp_apply_settings(const cc_settings_t *s);

void app_main(void)
{
    ESP_LOGI(TAG, "%s v%s startet (HW %s)", CC_FW_NAME, CC_FW_VERSION, CC_HW_CODENAME);

    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        /* betrifft nur die interne NVS-Partition (Einstellungen), nie die SD-Karte */
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);

    ESP_ERROR_CHECK(cc_can_init());
    ESP_ERROR_CHECK(toca_bsp_i2c_init());

    cc_clock_init();
    esp_lcd_panel_handle_t panel = NULL;
    esp_lcd_touch_handle_t touch = NULL;
    ESP_ERROR_CHECK(toca_bsp_lcd_init(2, &panel));
    if (toca_bsp_touch_init(&touch) != ESP_OK) {
        ESP_LOGE(TAG, "Touch-Initialisierung fehlgeschlagen");
        touch = NULL;
    }
    ESP_ERROR_CHECK(cc_lvgl_port_init(panel, touch));

    if (cc_storage_init() != ESP_OK) {
        ESP_LOGW(TAG, "Start ohne SD-Karte");
    }

    cc_settings_t s;
    cc_hal_settings_load(&s);
    if (s.vehicle >= 0) {
        cc_can_start(s.can_bitrate);
    }

    if (cc_lvgl_lock(-1)) {
        cc_ui_init();
        cc_lvgl_unlock();
    }
    cc_hal_esp_apply_settings(&s);

    if (cc_console_start() != ESP_OK) {
        ESP_LOGW(TAG, "USB-Konsole nicht gestartet");
    }
    ESP_LOGI(TAG, "Start abgeschlossen");
}
