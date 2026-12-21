#include "cc_can.h"
#include <string.h>
#include "driver/twai.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "toca_pins.h"

static const char *TAG = "cc_can";

#define RX_TASK_PRIO   (configMAX_PRIORITIES - 3)
#define RX_TASK_CORE   0
#define RX_TASK_STACK  4096
#define RX_QUEUE_LEN   512

static cc_frame_t *s_ring;                 /* PSRAM */
static volatile uint32_t s_wr;             /* monotoner Schreibindex */
static cc_sniffer_table_t *s_table;        /* PSRAM */
static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;
static volatile TaskHandle_t s_task;
static volatile bool s_running;
static volatile bool s_stop_req;

/* Statistik – nur vom RX-Task geschrieben, unter s_mux gelesen */
static cc_can_stats_t s_stats;
static uint64_t s_bits_window;
static uint32_t s_frames_window;
static uint32_t s_lost_reader;

static bool timing_for(uint32_t bitrate, twai_timing_config_t *t)
{
    /* Nur Bitraten mit offiziellen ESP-IDF-Makros (driver/twai.h) */
    switch (bitrate) {
    case 100000:  *t = (twai_timing_config_t)TWAI_TIMING_CONFIG_100KBITS(); return true;
    case 125000:  *t = (twai_timing_config_t)TWAI_TIMING_CONFIG_125KBITS(); return true;
    case 250000:  *t = (twai_timing_config_t)TWAI_TIMING_CONFIG_250KBITS(); return true;
    case 500000:  *t = (twai_timing_config_t)TWAI_TIMING_CONFIG_500KBITS(); return true;
    case 800000:  *t = (twai_timing_config_t)TWAI_TIMING_CONFIG_800KBITS(); return true;
    case 1000000: *t = (twai_timing_config_t)TWAI_TIMING_CONFIG_1MBITS();   return true;
    default: return false;
    }
}

bool cc_can_bitrate_supported(uint32_t bitrate)
{
    twai_timing_config_t t;
    return timing_for(bitrate, &t);
}

esp_err_t cc_can_init(void)
{
    if (s_ring) {
        return ESP_OK;
    }
    s_ring = heap_caps_calloc(CC_CAN_RING_SIZE, sizeof(cc_frame_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    s_table = heap_caps_calloc(1, sizeof(cc_sniffer_table_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!s_ring || !s_table) {
        ESP_LOGE(TAG, "Kein PSRAM für Ringpuffer/Tabelle");
        return ESP_ERR_NO_MEM;
    }
    s_stats.listen_only = true;
    s_stats.state_text = "Gestoppt";
    return ESP_OK;
}

static void push_frame(const cc_frame_t *f)
{
    uint32_t w = s_wr;
    s_ring[w & (CC_CAN_RING_SIZE - 1)] = *f;
    __atomic_store_n(&s_wr, w + 1, __ATOMIC_RELEASE);

    taskENTER_CRITICAL(&s_mux);
    cc_sniffer_update(s_table, f);
    s_stats.rx_frames++;
    if (f->flags & CC_FRAME_FLAG_EXT) {
        s_stats.rx_ext++;
    } else {
        s_stats.rx_std++;
    }
    taskEXIT_CRITICAL(&s_mux);
    s_bits_window += cc_frame_bits(f);
    s_frames_window++;
}

static void second_tick(void)
{
    twai_status_info_t st;
    bool have = twai_get_status_info(&st) == ESP_OK;
    taskENTER_CRITICAL(&s_mux);
    cc_sniffer_tick_1s(s_table);
    s_stats.frames_per_s = s_frames_window;
    s_stats.bus_load_pct = s_stats.bitrate ? (float)s_bits_window * 100.0f / (float)s_stats.bitrate : 0.0f;
    s_stats.unique_ids = s_table->n;
    s_stats.lost_queue = s_lost_reader;
    if (have) {
        s_stats.lost_hw = st.rx_missed_count + st.rx_overrun_count;
        s_stats.bus_errors = st.bus_error_count;
        s_stats.rx_error_counter = st.rx_error_counter;
        switch (st.state) {
        case TWAI_STATE_RUNNING:    s_stats.state_text = "Aktiv (Listen-only)"; break;
        case TWAI_STATE_BUS_OFF:    s_stats.state_text = "Bus-Off"; break;
        case TWAI_STATE_RECOVERING: s_stats.state_text = "Wiederherstellung"; break;
        default:                    s_stats.state_text = "Gestoppt"; break;
        }
    }
    taskEXIT_CRITICAL(&s_mux);
    s_bits_window = 0;
    s_frames_window = 0;
    if (have && st.state == TWAI_STATE_BUS_OFF) {
        /* Im Listen-only-Modus praktisch nicht erreichbar (kein Senden). Sicherheitshalber. */
        twai_initiate_recovery();
    }
}

static void rx_task(void *arg)
{
    (void)arg;
    twai_message_t msg;
    int64_t next_tick = esp_timer_get_time() + 1000000;
    while (!s_stop_req) {
        if (twai_receive(&msg, pdMS_TO_TICKS(50)) == ESP_OK) {
            cc_frame_t f = {
                .ts_us = (uint64_t)esp_timer_get_time(),
                .id = msg.identifier,
                .dlc = msg.data_length_code > 8 ? 8 : msg.data_length_code,
                .flags = (uint8_t)((msg.extd ? CC_FRAME_FLAG_EXT : 0) | (msg.rtr ? CC_FRAME_FLAG_RTR : 0)),
            };
            if (!msg.rtr) {
                memcpy(f.data, msg.data, f.dlc);
            }
            push_frame(&f);
        }
        int64_t now = esp_timer_get_time();
        if (now >= next_tick) {
            next_tick = now + 1000000;
            second_tick();
        }
    }
    s_task = NULL;
    vTaskDelete(NULL);
}

static esp_err_t passive_stop(void);
static esp_err_t passive_start(uint32_t bitrate)
{
    esp_err_t err = cc_can_init();
    if (err != ESP_OK) {
        return err;
    }
    if (s_running) {
        if (passive_stop()!=ESP_OK) return ESP_FAIL;
    }
    twai_timing_config_t t;
    if (!timing_for(bitrate, &t)) {
        return ESP_ERR_NOT_SUPPORTED;
    }
    /* LISTEN_ONLY ist fest verdrahtet – Projektregel "keine unkontrollierten Sendebefehle". */
    twai_general_config_t g = TWAI_GENERAL_CONFIG_DEFAULT(TOCA_CAN_TX, TOCA_CAN_RX, TWAI_MODE_LISTEN_ONLY);
    g.rx_queue_len = RX_QUEUE_LEN;
    g.tx_queue_len = 0;
    g.alerts_enabled = TWAI_ALERT_NONE;
#if CONFIG_TWAI_ISR_IN_IRAM
    g.intr_flags = ESP_INTR_FLAG_IRAM;
#endif
    twai_filter_config_t fcfg = TWAI_FILTER_CONFIG_ACCEPT_ALL();
    err = twai_driver_install(&g, &t, &fcfg);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "twai_driver_install: %s", esp_err_to_name(err));
        return err;
    }
    err = twai_start();
    if (err != ESP_OK) {
        twai_driver_uninstall();
        return err;
    }
    taskENTER_CRITICAL(&s_mux);
    s_stats.listen_only = true;
    s_stats.running = true;
    s_stats.bitrate = bitrate;
    s_stats.state_text = "Aktiv (Listen-only)";
    taskEXIT_CRITICAL(&s_mux);
    s_stop_req = false;
    s_running = true;
    TaskHandle_t handle=NULL;
    if (xTaskCreatePinnedToCore(rx_task, "can_rx", RX_TASK_STACK, NULL, RX_TASK_PRIO, &handle, RX_TASK_CORE)!=pdPASS) {
        passive_stop();
        return ESP_ERR_NO_MEM;
    }
    s_task=handle;
    ESP_LOGI(TAG, "CAN gestartet: %lu bit/s, LISTEN-ONLY, TX=%d RX=%d", (unsigned long)bitrate, TOCA_CAN_TX, TOCA_CAN_RX);
    return ESP_OK;
}

static esp_err_t passive_stop(void)
{
    if (!s_running) {
        return ESP_OK;
    }
    s_stop_req = true;
    for (int i = 0; i < 40 && s_task; i++) {
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    if (s_task || twai_stop()!=ESP_OK || twai_driver_uninstall()!=ESP_OK) return ESP_FAIL;
    s_running = false;
    taskENTER_CRITICAL(&s_mux);
    s_stats.running = false;
    s_stats.state_text = "Gestoppt";
    s_stats.frames_per_s = 0;
    s_stats.bus_load_pct = 0;
    taskEXIT_CRITICAL(&s_mux);
    ESP_LOGI(TAG, "CAN gestoppt");
    return ESP_OK;
}

bool cc_can_is_running(void)
{
    return s_running;
}

void cc_can_get_stats(cc_can_stats_t *out)
{
    taskENTER_CRITICAL(&s_mux);
    *out = s_stats;
    taskEXIT_CRITICAL(&s_mux);
    out->simulated = false;
}

uint32_t cc_can_copy_table(cc_sniff_entry_t *out, uint32_t max)
{
    if (!s_table) {
        return 0;
    }
    /* Kopie in Blöcken, damit der Spinlock nur kurz gehalten wird */
    uint32_t n = 0;
    for (uint32_t i = 0;; i += 32) {
        taskENTER_CRITICAL(&s_mux);
        uint32_t total = s_table->n;
        uint32_t cnt = 0;
        while (i + cnt < total && cnt < 32 && n < max) {
            out[n++] = s_table->e[i + cnt];
            cnt++;
        }
        taskEXIT_CRITICAL(&s_mux);
        if (i + 32 >= total || n >= max) {
            break;
        }
    }
    cc_sniffer_sort_by_id(out, n);
    return n;
}

void cc_can_reset_table(void)
{
    if (!s_table) {
        return;
    }
    taskENTER_CRITICAL(&s_mux);
    s_table->n = 0;
    s_table->overflow = 0;
    s_stats.unique_ids = 0;
    taskEXIT_CRITICAL(&s_mux);
}

void cc_can_reader_attach(cc_can_reader_t *r)
{
    r->rd = __atomic_load_n(&s_wr, __ATOMIC_ACQUIRE);
    r->lost = 0;
}

uint32_t cc_can_reader_read(cc_can_reader_t *r, cc_frame_t *out, uint32_t max)
{
    if (!s_ring) {
        return 0;
    }
    uint32_t w = __atomic_load_n(&s_wr, __ATOMIC_ACQUIRE);
    if (w - r->rd > CC_CAN_RING_SIZE) {
        uint32_t lost = w - r->rd - CC_CAN_RING_SIZE;
        r->lost += lost;
        cc_can_report_reader_loss(lost);
        r->rd = w - CC_CAN_RING_SIZE;
    }
    uint32_t avail = w - r->rd;
    uint32_t n = avail < max ? avail : max;
    for (uint32_t i = 0; i < n; i++) {
        out[i] = s_ring[(r->rd + i) & (CC_CAN_RING_SIZE - 1)];
    }
    /* Wurde während des Kopierens überschrieben? Dann die betroffenen Einträge verwerfen. */
    uint32_t w2 = __atomic_load_n(&s_wr, __ATOMIC_ACQUIRE);
    uint32_t oldest_valid = w2 - CC_CAN_RING_SIZE;
    uint32_t skip = 0;
    if ((int32_t)(oldest_valid - r->rd) > 0) {
        skip = oldest_valid - r->rd;
        if (skip > n) {
            skip = n;
        }
        r->lost += skip;
        cc_can_report_reader_loss(skip);
        memmove(out, out + skip, (n - skip) * sizeof(cc_frame_t));
    }
    r->rd += n;
    return n - skip;
}

void cc_can_report_reader_loss(uint32_t n)
{
    __atomic_fetch_add(&s_lost_reader, n, __ATOMIC_RELAXED);
}

uint32_t cc_can_copy_recent(cc_frame_t *out, uint32_t max)
{
    if (!s_ring) {
        return 0;
    }
    uint32_t w = __atomic_load_n(&s_wr, __ATOMIC_ACQUIRE);
    uint32_t n = w < max ? w : max;
    for (uint32_t i = 0; i < n; i++) {
        out[i] = s_ring[(w - 1 - i) & (CC_CAN_RING_SIZE - 1)];   /* neueste zuerst */
    }
    return n;
}

#include "diagnosis.inc"
