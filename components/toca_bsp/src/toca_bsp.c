/*
 * ToCa BSP – I2C, CH422G, RGB-LCD, GT911, Backlight.
 * Ablauf und Parameter übernommen aus Waveshare
 * examples/ESP-IDF/09_lvgl_v9_demo/components/waveshare_rgb_lcd_port.c (SPDX CC0-1.0).
 */
#include "toca_bsp.h"
#include "driver/i2c.h"
#include "driver/gpio.h"
#include "esp_lcd_panel_rgb.h"
#include "esp_lcd_touch_gt911.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

static const char *TAG = "toca_bsp";
#define I2C_TIMEOUT_TICKS pdMS_TO_TICKS(100)

static bool s_i2c_ok;
static SemaphoreHandle_t s_exio_lock;
/* Startzustand: LCD nicht im Reset, SD deselektiert, Touch im Reset, Backlight aus */
static uint8_t s_exio = TOCA_EXIO_LCD_RST | TOCA_EXIO_SD_CS;

esp_err_t toca_bsp_i2c_init(void)
{
    if (s_i2c_ok) {
        return ESP_OK;
    }
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = TOCA_I2C_SDA,
        .scl_io_num = TOCA_I2C_SCL,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = TOCA_I2C_FREQ_HZ,
    };
    esp_err_t err = i2c_param_config(TOCA_I2C_PORT, &conf);
    if (err == ESP_OK) {
        err = i2c_driver_install(TOCA_I2C_PORT, conf.mode, 0, 0, 0);
    }
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "I2C init fehlgeschlagen: %s", esp_err_to_name(err));
        return err;
    }
    s_exio_lock = xSemaphoreCreateMutex();
    s_i2c_ok = true;

    /* CH422G: IO0..IO7 als Ausgänge (wie Waveshare-Beispiele) */
    uint8_t mode = TOCA_CH422G_MODE_IO_OE;
    err = i2c_master_write_to_device(TOCA_I2C_PORT, TOCA_CH422G_ADDR_MODE, &mode, 1, I2C_TIMEOUT_TICKS);
    if (err == ESP_OK) {
        err = i2c_master_write_to_device(TOCA_I2C_PORT, TOCA_CH422G_ADDR_OUT, &s_exio, 1, I2C_TIMEOUT_TICKS);
    }
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "CH422G nicht erreichbar: %s", esp_err_to_name(err));
    }
    return err;
}

esp_err_t toca_exio_write(uint8_t mask, bool level)
{
    if (!s_i2c_ok) {
        return ESP_ERR_INVALID_STATE;
    }
    xSemaphoreTake(s_exio_lock, portMAX_DELAY);
    uint8_t v = level ? (s_exio | mask) : (s_exio & (uint8_t)~mask);
    esp_err_t err = i2c_master_write_to_device(TOCA_I2C_PORT, TOCA_CH422G_ADDR_OUT, &v, 1, I2C_TIMEOUT_TICKS);
    if (err == ESP_OK) {
        s_exio = v;
    }
    xSemaphoreGive(s_exio_lock);
    return err;
}

uint8_t toca_exio_get_shadow(void)
{
    return s_exio;
}

esp_err_t toca_bsp_backlight(bool on)
{
    return toca_exio_write(TOCA_EXIO_LCD_BL, on);
}

esp_err_t toca_bsp_lcd_init(uint8_t fb_count, esp_lcd_panel_handle_t *panel)
{
    const int data_pins[16] = TOCA_LCD_PIN_DATA;
    esp_lcd_rgb_panel_config_t cfg = {
        .clk_src = LCD_CLK_SRC_DEFAULT,
        .timings = {
            .pclk_hz = TOCA_LCD_PCLK_HZ,
            .h_res = TOCA_LCD_H_RES,
            .v_res = TOCA_LCD_V_RES,
            .hsync_pulse_width = TOCA_LCD_HSYNC_PW,
            .hsync_back_porch = TOCA_LCD_HSYNC_BP,
            .hsync_front_porch = TOCA_LCD_HSYNC_FP,
            .vsync_pulse_width = TOCA_LCD_VSYNC_PW,
            .vsync_back_porch = TOCA_LCD_VSYNC_BP,
            .vsync_front_porch = TOCA_LCD_VSYNC_FP,
            .flags.pclk_active_neg = 1,
        },
        .data_width = 16,
        .bits_per_pixel = 16,
        .num_fbs = fb_count,
        .bounce_buffer_size_px = TOCA_LCD_H_RES * 10,
        .dma_burst_size = 64,
        .hsync_gpio_num = TOCA_LCD_PIN_HSYNC,
        .vsync_gpio_num = TOCA_LCD_PIN_VSYNC,
        .de_gpio_num = TOCA_LCD_PIN_DE,
        .pclk_gpio_num = TOCA_LCD_PIN_PCLK,
        .disp_gpio_num = -1,
        .flags.fb_in_psram = 1,
    };
    for (int i = 0; i < 16; i++) {
        cfg.data_gpio_nums[i] = data_pins[i];
    }
    ESP_LOGI(TAG, "RGB-Panel %dx%d, %d Framebuffer", TOCA_LCD_H_RES, TOCA_LCD_V_RES, fb_count);
    esp_err_t err = esp_lcd_new_rgb_panel(&cfg, panel);
    if (err == ESP_OK) {
        err = esp_lcd_panel_init(*panel);
    }
    return err;
}

esp_err_t toca_bsp_touch_init(esp_lcd_touch_handle_t *touch)
{
    esp_err_t err = toca_bsp_i2c_init();
    if (err != ESP_OK) {
        return err;
    }
    /* GT911-Reset mit Adresswahl über INT-Pegel – Ablauf wie Waveshare waveshare_esp32_s3_touch_reset() */
    gpio_config_t io = {
        .pin_bit_mask = 1ULL << TOCA_TOUCH_PIN_INT,
        .mode = GPIO_MODE_OUTPUT,
    };
    gpio_config(&io);
    toca_exio_write(TOCA_EXIO_TP_RST, false);
    esp_rom_delay_us(100 * 1000);
    gpio_set_level(TOCA_TOUCH_PIN_INT, 0);
    esp_rom_delay_us(100 * 1000);
    toca_exio_write(TOCA_EXIO_TP_RST, true);
    esp_rom_delay_us(200 * 1000);

    esp_lcd_panel_io_handle_t tp_io = NULL;
    esp_lcd_panel_io_i2c_config_t io_cfg = ESP_LCD_TOUCH_IO_I2C_GT911_CONFIG();
    io_cfg.scl_speed_hz = 0; /* Legacy-I2C-Treiber: Takt kommt aus i2c_param_config */
    err = esp_lcd_new_panel_io_i2c((esp_lcd_i2c_bus_handle_t)TOCA_I2C_PORT, &io_cfg, &tp_io);
    if (err != ESP_OK) {
        return err;
    }
    esp_lcd_touch_config_t tp_cfg = {
        .x_max = TOCA_LCD_H_RES,
        .y_max = TOCA_LCD_V_RES,
        .rst_gpio_num = -1,
        .int_gpio_num = -1,
    };
    return esp_lcd_touch_new_i2c_gt911(tp_io, &tp_cfg, touch);
}
