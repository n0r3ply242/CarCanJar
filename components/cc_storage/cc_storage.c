#include "cc_storage.h"
#include <stdio.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <inttypes.h>
#include <unistd.h>
#include "toca_bsp.h"
#include "cc_can.h"
#include "cc_savvycan.h"
#include "esp_vfs_fat.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"

static const char *TAG = "cc_storage";
#define LOG_DIR       TOCA_SD_MOUNT_POINT "/carcanjar"
#define WRITE_BUF     (32 * 1024)
#define BATCH         128

static SemaphoreHandle_t s_lock;
static TaskHandle_t s_task;
static volatile bool s_active, s_stop;
static FILE *s_f;
static char s_path[96], s_marker_path[96];
static uint64_t s_bytes, s_frames, s_t0_us;
static uint32_t s_markers, s_dropped;
static cc_can_reader_t s_reader;

esp_err_t cc_storage_init(void)
{
    if (!s_lock) {
        s_lock = xSemaphoreCreateMutex();
    }
    esp_err_t err = toca_bsp_sd_mount(NULL);
    if (err == ESP_OK) {
        mkdir(LOG_DIR, 0775);
    }
    return err;
}

bool cc_storage_remount(void)
{
    if (s_active) {
        return true;
    }
    toca_bsp_sd_unmount();
    return cc_storage_init() == ESP_OK;
}

void cc_storage_get_info(cc_sd_info_t *out)
{
    memset(out, 0, sizeof(*out));
    sdmmc_card_t *card = toca_bsp_sd_card();
    if (!card) {
        return;
    }
    out->mounted = out->present = true;
    snprintf(out->card_name, sizeof(out->card_name), "%s", card->cid.name);
    uint64_t total = 0, free_b = 0;
    if (esp_vfs_fat_info(TOCA_SD_MOUNT_POINT, &total, &free_b) == ESP_OK) {
        out->total_bytes = total;
        out->free_bytes = free_b;
    }
}

static int next_index(void)
{
    int max = 0;
    DIR *d = opendir(LOG_DIR);
    if (!d) {
        return 1;
    }
    struct dirent *e;
    while ((e = readdir(d)) != NULL) {
        int n;
        if (sscanf(e->d_name, "can_%4d.csv", &n) == 1 && n > max && !strstr(e->d_name, "marker")) {
            max = n;
        }
    }
    closedir(d);
    return max + 1;
}

static void logger_task(void *arg)
{
    (void)arg;
    cc_frame_t *batch = heap_caps_malloc(sizeof(cc_frame_t) * BATCH, MALLOC_CAP_SPIRAM);
    char row[CC_SAVVYCAN_ROW_MAX];
    int64_t last_flush = esp_timer_get_time();
    while (!s_stop && batch) {
        uint32_t n = cc_can_reader_read(&s_reader, batch, BATCH);
        for (uint32_t i = 0; i < n; i++) {
            cc_frame_t f = batch[i];
            f.ts_us -= s_t0_us;   /* Zeitstempel relativ zum Aufnahmebeginn */
            int len = cc_savvycan_format_row(row, sizeof(row), &f, 0);
            if (len > 0 && fwrite(row, 1, (size_t)len, s_f) == (size_t)len) {
                s_bytes += (uint64_t)len;
                s_frames++;
            } else {
                s_dropped++;
            }
        }
        s_dropped = s_reader.lost;
        int64_t now = esp_timer_get_time();
        if (now - last_flush > 2000000) {
            fflush(s_f);
            fsync(fileno(s_f));
            last_flush = now;
        }
        if (n < BATCH) {
            vTaskDelay(pdMS_TO_TICKS(20));
        }
    }
    free(batch);
    s_task = NULL;
    vTaskDelete(NULL);
}

bool cc_logger_start(void)
{
    if (s_active) {
        return true;
    }
    if (!toca_bsp_sd_card()) {
        ESP_LOGW(TAG, "Keine SD-Karte – Aufzeichnung nicht möglich");
        return false;
    }
    xSemaphoreTake(s_lock, portMAX_DELAY);
    mkdir(LOG_DIR, 0775);
    int idx = next_index();
    snprintf(s_path, sizeof(s_path), LOG_DIR "/can_%04d.csv", idx);
    snprintf(s_marker_path, sizeof(s_marker_path), LOG_DIR "/can_%04d_marker.csv", idx);
    s_f = fopen(s_path, "w");
    if (!s_f) {
        xSemaphoreGive(s_lock);
        ESP_LOGE(TAG, "Datei %s kann nicht angelegt werden", s_path);
        return false;
    }
    setvbuf(s_f, NULL, _IOFBF, WRITE_BUF);
    fputs(CC_SAVVYCAN_HEADER, s_f);
    s_bytes = strlen(CC_SAVVYCAN_HEADER);
    s_frames = 0;
    s_markers = 0;
    s_dropped = 0;
    s_t0_us = (uint64_t)esp_timer_get_time();
    cc_can_reader_attach(&s_reader);
    s_stop = false;
    s_active = true;
    xTaskCreatePinnedToCore(logger_task, "can_log", 6144, NULL, 5, &s_task, 0);
    xSemaphoreGive(s_lock);
    ESP_LOGI(TAG, "Aufzeichnung gestartet: %s", s_path);
    return true;
}

void cc_logger_stop(void)
{
    if (!s_active) {
        return;
    }
    s_stop = true;
    for (int i = 0; i < 100 && s_task; i++) {
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    xSemaphoreTake(s_lock, portMAX_DELAY);
    fflush(s_f);
    fsync(fileno(s_f));
    fclose(s_f);
    s_f = NULL;
    s_active = false;
    xSemaphoreGive(s_lock);
    ESP_LOGI(TAG, "Aufzeichnung beendet: %s, %" PRIu64 " Frames, %" PRIu32 " verloren", s_path, s_frames, s_dropped);
}

void cc_logger_get_status(cc_log_status_t *out)
{
    memset(out, 0, sizeof(*out));
    out->active = s_active;
    snprintf(out->path, sizeof(out->path), "%s", s_path);
    out->bytes = s_bytes;
    out->frames = s_frames;
    out->markers = s_markers;
    out->dropped = s_dropped;
    if (s_active) {
        out->duration_s = (uint32_t)(((uint64_t)esp_timer_get_time() - s_t0_us) / 1000000ull);
    }
}

bool cc_logger_marker(const char *label)
{
    if (!s_active) {
        return false;
    }
    FILE *m = fopen(s_marker_path, s_markers ? "a" : "w");
    if (!m) {
        return false;
    }
    if (s_markers == 0) {
        fputs("Time Stamp,Marker\n", m);
    }
    s_markers++;
    fprintf(m, "%" PRIu64 ",%s %" PRIu32 "\n", (uint64_t)esp_timer_get_time() - s_t0_us, label ? label : "Marker", s_markers);
    fclose(m);
    return true;
}

int cc_logger_list(char names[][32], uint64_t *sizes, int max)
{
    DIR *d = opendir(LOG_DIR);
    if (!d) {
        return 0;
    }
    int n = 0;
    struct dirent *e;
    char p[320];
    while ((e = readdir(d)) != NULL && n < max) {
        if (e->d_name[0] == '.') continue;
        strlcpy(names[n], e->d_name, 32);
        snprintf(p, sizeof(p), LOG_DIR "/%s", e->d_name);
        struct stat st;
        sizes[n] = (stat(p, &st) == 0) ? (uint64_t)st.st_size : 0;
        n++;
    }
    closedir(d);
    return n;
}
