/*
 * HAL des PC-Simulators.
 * ALLE CAN-DATEN HIER SIND SIMULATIONSDATEN (künstlich erzeugt, keine Fahrzeugdaten).
 * Die UI kennzeichnet das mit dem Badge "SIMULATION" (cc_hal_is_simulation()).
 */
#include "cc_hal.h"
#include "cc_savvycan.h"
#include "lvgl.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <sys/stat.h>
#include <dirent.h>

#define RING 4096
#define SD_DIR "sim_sd/carcanjar"

static cc_sniffer_table_t s_tab;
static cc_frame_t s_ring[RING];
static uint32_t s_wr;
static cc_can_stats_t s_st = { .listen_only = true, .simulated = true, .state_text = "Gestoppt" };
static uint64_t s_now_us, s_next_sec_us, s_bits_win;
static uint32_t s_frames_win;
static bool s_paused;
static cc_settings_t s_set = { .vehicle = -1, .can_bitrate = 500000, .backlight_on = true };
static FILE *s_log;
static cc_log_status_t s_ls;
static uint64_t s_log_t0;

/* Simulierter Bus: künstliche IDs mit festen Perioden (frei gewählt, KEIN Fahrzeugbezug) */
typedef struct { uint32_t id; bool ext; uint8_t dlc; uint32_t period_us; uint64_t next; uint8_t d[8]; int kind; } sim_id_t;
static sim_id_t s_ids[] = {
    { 0x100, false, 8, 10000, 0, {0}, 1 }, { 0x101, false, 8, 10000, 0, {0}, 0 },
    { 0x120, false, 8, 20000, 0, {0}, 2 }, { 0x1A0, false, 6, 20000, 0, {0}, 0 },
    { 0x200, false, 8, 50000, 0, {0}, 3 }, { 0x210, false, 8, 50000, 0, {0}, 1 },
    { 0x2F0, false, 4, 100000, 0, {0}, 0 }, { 0x300, false, 8, 100000, 0, {0}, 2 },
    { 0x350, false, 8, 100000, 0, {0}, 0 }, { 0x3A0, false, 8, 200000, 0, {0}, 4 },
    { 0x400, false, 8, 500000, 0, {0}, 0 }, { 0x480, false, 2, 1000000, 0, {0}, 0 },
    { 0x18FF0010, true, 8, 100000, 0, {0}, 1 }, { 0x18FF0020, true, 8, 100000, 0, {0}, 3 },
    { 0x1CFF00A0, true, 8, 1000000, 0, {0}, 0 },
};
#define N_IDS (sizeof(s_ids) / sizeof(s_ids[0]))
static bool s_event;   /* simuliertes "Ereignis" (Signal-Labor-Test) */

bool cc_hal_is_simulation(void) { return true; }
void cc_sim_set_event(bool on) { s_event = on; }

static void emit(sim_id_t *s)
{
    switch (s->kind) {
    case 1: s->d[7] = (uint8_t)((s->d[7] + 1) & 0x0F); s->d[6] = (uint8_t)(s->d[0] ^ s->d[7] ^ 0x5A); break; /* Zähler+Prüfsumme */
    case 2: { uint16_t v = (uint16_t)(2000 + (rand() % 64)); s->d[0] = (uint8_t)(v >> 8); s->d[1] = (uint8_t)v; } break; /* rauschender Wert */
    case 3: s->d[2] = s_event ? 0x01 : 0x00; break; /* reagiert auf simuliertes Ereignis */
    case 4: s->d[0]++; break;
    default: break;
    }
    cc_frame_t f = { .ts_us = s_now_us, .id = s->id, .dlc = s->dlc, .flags = s->ext ? CC_FRAME_FLAG_EXT : 0 };
    memcpy(f.data, s->d, 8);
    s_ring[s_wr++ % RING] = f;
    cc_sniffer_update(&s_tab, &f);
    s_st.rx_frames++;
    if (s->ext) s_st.rx_ext++; else s_st.rx_std++;
    s_bits_win += cc_frame_bits(&f);
    s_frames_win++;
    if (s_log) {
        char row[CC_SAVVYCAN_ROW_MAX];
        f.ts_us -= s_log_t0;
        int n = cc_savvycan_format_row(row, sizeof(row), &f, 0);
        fwrite(row, 1, (size_t)n, s_log);
        s_ls.bytes += (uint64_t)n;
        s_ls.frames++;
    }
}

/* Vom Simulator-Hauptprogramm mit der simulierten Zeit aufgerufen */
void cc_sim_step(uint64_t now_us)
{
    if (!s_st.running) {
        s_now_us = now_us;
        return;
    }
    while (s_now_us < now_us) {
        s_now_us += 1000;
        for (size_t i = 0; i < N_IDS; i++) {
            if (s_now_us >= s_ids[i].next) {
                s_ids[i].next = s_now_us + s_ids[i].period_us;
                emit(&s_ids[i]);
            }
        }
        if (s_now_us >= s_next_sec_us) {
            s_next_sec_us = s_now_us + 1000000;
            cc_sniffer_tick_1s(&s_tab);
            s_st.frames_per_s = s_frames_win;
            s_st.bus_load_pct = (float)s_bits_win * 100.0f / (float)s_st.bitrate;
            s_st.unique_ids = s_tab.n;
            s_frames_win = 0;
            s_bits_win = 0;
            if (s_ls.active) s_ls.duration_s = (uint32_t)((s_now_us - s_log_t0) / 1000000);
        }
    }
}

void cc_hal_get_sysinfo(cc_sysinfo_t *o)
{
    memset(o, 0, sizeof(*o));
    o->platform = "PC-Simulator";
    snprintf(o->chip, sizeof(o->chip), "Host-PC (SDL2)");
    o->uptime_s = (uint32_t)(s_now_us / 1000000);
    snprintf(o->idf_version, sizeof(o->idf_version), "-");
    snprintf(o->lvgl_version, sizeof(o->lvgl_version), "%d.%d.%d", lv_version_major(), lv_version_minor(), lv_version_patch());
}

bool cc_hal_get_time(int *h, int *m, int *s, int *d, int *mo, int *y)
{
    time_t t = time(NULL);
    struct tm *tm = localtime(&t);
    *h = tm->tm_hour; *m = tm->tm_min; *s = tm->tm_sec; *d = tm->tm_mday; *mo = tm->tm_mon + 1; *y = tm->tm_year + 1900;
    return true;
}

void cc_hal_settings_load(cc_settings_t *s) { *s = s_set; }
bool cc_hal_settings_save(const cc_settings_t *s) { s_set = *s; return true; }
void cc_sim_settings_preset(int vehicle) { s_set.vehicle = vehicle; }
void cc_hal_backlight_set(bool on) { (void)on; }

bool cc_hal_can_start(uint32_t bitrate)
{
    s_st.running = true;
    s_st.bitrate = bitrate;
    s_st.state_text = "Aktiv (Listen-only)";
    s_next_sec_us = s_now_us + 1000000;
    return true;
}
void cc_hal_can_stop(void) { s_st.running = false; s_st.state_text = "Gestoppt"; }
void cc_hal_can_get_stats(cc_can_stats_t *o) { *o = s_st; }

uint32_t cc_hal_can_get_table(cc_sniff_entry_t *out, uint32_t max)
{
    uint32_t n = s_tab.n < max ? s_tab.n : max;
    memcpy(out, s_tab.e, n * sizeof(*out));
    cc_sniffer_sort_by_id(out, n);
    return n;
}

uint32_t cc_hal_can_get_recent(cc_frame_t *out, uint32_t max)
{
    uint32_t n = s_wr < max ? s_wr : max;
    if (n > RING) n = RING;
    for (uint32_t i = 0; i < n; i++) out[i] = s_ring[(s_wr - 1 - i) % RING];
    return n;
}

void cc_hal_can_reset_table(void) { cc_sniffer_reset(&s_tab); }
void cc_hal_can_set_paused(bool p) { s_paused = p; }
bool cc_hal_can_is_paused(void) { return s_paused; }

void cc_hal_sd_get_info(cc_sd_info_t *o)
{
    memset(o, 0, sizeof(*o));
    o->mounted = o->present = true;
    o->total_bytes = 32ull * 1000 * 1000 * 1000;   /* simulierte Karte */
    o->free_bytes = 31ull * 1000 * 1000 * 1000;
    snprintf(o->card_name, sizeof(o->card_name), "SIM");
}
bool cc_hal_sd_remount(void) { return true; }

bool cc_hal_log_start(void)
{
    mkdir("sim_sd", 0775);
    mkdir(SD_DIR, 0775);
    for (int i = 1; i < 10000; i++) {
        snprintf(s_ls.path, sizeof(s_ls.path), SD_DIR "/can_%04d.csv", i);
        FILE *t = fopen(s_ls.path, "r");
        if (!t) break;
        fclose(t);
    }
    s_log = fopen(s_ls.path, "w");
    if (!s_log) return false;
    fputs(CC_SAVVYCAN_HEADER, s_log);
    s_ls.active = true;
    s_ls.bytes = strlen(CC_SAVVYCAN_HEADER);
    s_ls.frames = 0;
    s_ls.markers = 0;
    s_ls.duration_s = 0;
    s_log_t0 = s_now_us;
    return true;
}

void cc_hal_log_stop(void)
{
    if (s_log) fclose(s_log);
    s_log = NULL;
    s_ls.active = false;
}

void cc_hal_log_get_status(cc_log_status_t *o) { *o = s_ls; }
bool cc_hal_log_marker(const char *l) { (void)l; if (!s_ls.active) return false; s_ls.markers++; return true; }

int cc_hal_log_list(char names[][32], uint64_t *sizes, int max)
{
    DIR *d = opendir(SD_DIR);
    if (!d) return 0;
    int n = 0;
    struct dirent *e;
    char p[300];
    while ((e = readdir(d)) && n < max) {
        if (e->d_name[0] == '.') continue;
        snprintf(names[n], 32, "%.31s", e->d_name);
        snprintf(p, sizeof(p), SD_DIR "/%s", e->d_name);
        struct stat st;
        sizes[n++] = stat(p, &st) == 0 ? (uint64_t)st.st_size : 0;
    }
    closedir(d);
    return n;
}
