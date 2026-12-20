#include "cc_lvgl_port.h"
#include "esp_lcd_panel_rgb.h"
#include "esp_timer.h"
#include "esp_attr.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"

static const char *TAG = "cc_lvgl";

#define LVGL_TICK_MS        2
#define LVGL_TASK_MIN_MS    2
#define LVGL_TASK_MAX_MS    100
#define LVGL_TASK_STACK     (10 * 1024)
#define LVGL_TASK_PRIO      2      /* niedriger als CAN-Empfang (siehe cc_can) */
#define LVGL_TASK_CORE      1      /* CAN läuft auf Core 0 */

static SemaphoreHandle_t s_lock;
static DRAM_ATTR TaskHandle_t s_task;
static esp_lcd_touch_handle_t s_touch;

/* RGB-ISR: nur interner RAM und FreeRTOS-FromISR-API. */
static bool IRAM_ATTR on_fb_complete(esp_lcd_panel_handle_t panel, const esp_lcd_rgb_panel_event_data_t *ed, void *ctx)
{
    (void)panel; (void)ed; (void)ctx;
    BaseType_t yield = pdFALSE;
    if (s_task) {
        vTaskNotifyGiveFromISR(s_task, &yield);
    }
    return yield == pdTRUE;
}

static void flush_wait_cb(lv_display_t *disp)
{
    if (lv_display_flush_is_last(disp)) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    }
    lv_display_flush_ready(disp);
}

static void flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px)
{
    (void)area;
    esp_lcd_panel_handle_t panel = lv_display_get_user_data(disp);
    if (!lv_display_flush_is_last(disp)) {
        lv_display_flush_ready(disp);
        return;
    }
    ulTaskNotifyTake(pdTRUE, 0);
    /* Direct-Mode: komplettes Bild umschalten (kein Kopieren, nur Pufferwechsel) */
    esp_lcd_panel_draw_bitmap(panel, 0, 0, lv_display_get_horizontal_resolution(disp),
                              lv_display_get_vertical_resolution(disp), px);
}

static void touch_read_cb(lv_indev_t *indev, lv_indev_data_t *data)
{
    (void)indev;
    esp_lcd_touch_point_data_t pt[1];
    uint8_t cnt = 0;
    esp_lcd_touch_read_data(s_touch);
    esp_err_t err = esp_lcd_touch_get_data(s_touch, pt, &cnt, 1);
    if (err == ESP_OK && cnt > 0) {
        data->point.x = pt[0].x;
        data->point.y = pt[0].y;
        data->state = LV_INDEV_STATE_PRESSED;
    } else {
        data->state = LV_INDEV_STATE_RELEASED;
    }
}

static void tick_cb(void *arg)
{
    (void)arg;
    lv_tick_inc(LVGL_TICK_MS);
}

static void lvgl_task(void *arg)
{
    (void)arg;
    ESP_LOGI(TAG, "LVGL-Task läuft auf Core %d", xPortGetCoreID());
    for (;;) {
        uint32_t next = LVGL_TASK_MAX_MS;
        if (xSemaphoreTakeRecursive(s_lock, portMAX_DELAY) == pdTRUE) {
            next = lv_timer_handler();
            xSemaphoreGiveRecursive(s_lock);
        }
        if (next < LVGL_TASK_MIN_MS) next = LVGL_TASK_MIN_MS;
        if (next > LVGL_TASK_MAX_MS) next = LVGL_TASK_MAX_MS;
        vTaskDelay(pdMS_TO_TICKS(next));
    }
}

bool cc_lvgl_lock(int timeout_ms)
{
    TickType_t t = timeout_ms < 0 ? portMAX_DELAY : pdMS_TO_TICKS(timeout_ms);
    return xSemaphoreTakeRecursive(s_lock, t) == pdTRUE;
}

void cc_lvgl_unlock(void)
{
    xSemaphoreGiveRecursive(s_lock);
}

esp_err_t cc_lvgl_port_init(esp_lcd_panel_handle_t panel, esp_lcd_touch_handle_t touch)
{
    s_lock = xSemaphoreCreateRecursiveMutex();
    s_touch = touch;
    lv_init();

    int hres = 800, vres = 480;
    void *fb1 = NULL, *fb2 = NULL;
    esp_err_t err = esp_lcd_rgb_panel_get_frame_buffer(panel, 2, &fb1, &fb2);
    if (err != ESP_OK) {
        return err;
    }
    lv_display_t *disp = lv_display_create(hres, vres);
    lv_display_set_user_data(disp, panel);
    lv_display_set_color_format(disp, LV_COLOR_FORMAT_RGB565);
    lv_display_set_buffers(disp, fb1, fb2, hres * vres * 2, LV_DISPLAY_RENDER_MODE_DIRECT);
    lv_display_set_flush_cb(disp, flush_cb);
    lv_display_set_flush_wait_cb(disp, flush_wait_cb);

    esp_lcd_rgb_panel_event_callbacks_t cbs = {
        .on_frame_buf_complete = on_fb_complete,
    };
    err = esp_lcd_rgb_panel_register_event_callbacks(panel, &cbs, NULL);
    if (err != ESP_OK) {
        return err;
    }

    if (touch) {
        lv_indev_t *indev = lv_indev_create();
        lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
        lv_indev_set_display(indev, disp);
        lv_indev_set_read_cb(indev, touch_read_cb);
    } else {
        ESP_LOGW(TAG, "Kein Touch-Controller – Bedienung nicht möglich");
    }

    const esp_timer_create_args_t targs = { .callback = tick_cb, .name = "lv_tick" };
    esp_timer_handle_t tick;
    ESP_ERROR_CHECK(esp_timer_create(&targs, &tick));
    ESP_ERROR_CHECK(esp_timer_start_periodic(tick, LVGL_TICK_MS * 1000));

    BaseType_t ok = xTaskCreatePinnedToCore(lvgl_task, "lvgl", LVGL_TASK_STACK, NULL,
                                            LVGL_TASK_PRIO, &s_task, LVGL_TASK_CORE);
    return ok == pdPASS ? ESP_OK : ESP_ERR_NO_MEM;
}
