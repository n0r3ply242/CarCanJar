/*
 * CarCanJar – Hardware-Abstraktion (HAL) zwischen UI und Plattform.
 *
 * Implementierungen:
 *   - Firmware:   main/cc_hal_esp.c      (echte Hardware ToCa)
 *   - Simulator:  simulator/cc_hal_sim.c (SIMULATIONSDATEN, in der UI gekennzeichnet)
 *
 * Es gibt bewusst KEINE Sendefunktion für CAN. Aktives Senden ist in V0.1.0 nicht vorgesehen.
 */
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "cc_can_types.h"
#include "cc_sniffer.h"
#include "cc_vehicle.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int      vehicle;          /**< cc_vehicle_id_t oder -1 = noch nicht gewählt */
    uint32_t can_bitrate;      /**< bit/s */
    bool     backlight_on;
    bool     debug_log;        /**< ausführliche Debug-Ausgaben auf USB */
    bool     usb_can_stream;   /**< CAN-Frames als Text auf USB ausgeben */
} cc_settings_t;

typedef struct {
    bool     mounted;
    bool     present;
    uint64_t total_bytes;
    uint64_t free_bytes;
    char     card_name[16];
} cc_sd_info_t;

typedef struct {
    bool     active;
    char     path[96];
    uint64_t bytes;
    uint64_t frames;
    uint32_t duration_s;
    uint32_t markers;
    uint32_t dropped;
} cc_log_status_t;

typedef struct {
    const char *platform;      /**< "ESP32-S3 (ToCa)" / "PC-Simulator" */
    char     chip[48];
    uint32_t cpu_mhz;
    uint32_t flash_bytes;
    uint32_t psram_total;
    uint32_t psram_free;
    uint32_t heap_free;
    uint32_t heap_min_free;
    uint32_t uptime_s;
    char     idf_version[32];
    char     lvgl_version[16];
} cc_sysinfo_t;

/* --- allgemein --- */
bool cc_hal_is_simulation(void);
void cc_hal_get_sysinfo(cc_sysinfo_t *out);
/** Lokale Uhrzeit, falls gesetzt. false = keine gültige Zeit (RTC noch nicht eingebunden). */
#ifdef ESP_PLATFORM
void cc_clock_init(void);
void cc_clock_online(void);
void cc_time_text(char *dst,size_t cap);
#endif
bool cc_hal_get_time(int *h, int *m, int *s, int *day, int *mon, int *year);

/* --- Einstellungen (NVS bzw. Datei) --- */
void cc_hal_settings_load(cc_settings_t *s);
bool cc_hal_settings_save(const cc_settings_t *s);

/* --- Display --- */
void cc_hal_backlight_set(bool on);

/* --- CAN (nur Empfang!) --- */
bool cc_hal_can_start(uint32_t bitrate);
void cc_hal_can_stop(void);
void cc_hal_can_get_stats(cc_can_stats_t *out);
/** Kopiert die Sniffer-Tabelle (sortiert nach ID). Rückgabe: Anzahl Einträge. */
uint32_t cc_hal_can_get_table(cc_sniff_entry_t *out, uint32_t max);
/** Letzte Frames (neueste zuerst). Rückgabe: Anzahl. */
uint32_t cc_hal_can_get_recent(cc_frame_t *out, uint32_t max);
void cc_hal_can_reset_table(void);
void cc_hal_can_set_paused(bool paused);   /**< Anzeige einfrieren; Aufnahme läuft weiter */
bool cc_hal_can_is_paused(void);

/* --- SD-Karte / Aufzeichnung --- */
void cc_hal_sd_get_info(cc_sd_info_t *out);
bool cc_hal_sd_remount(void);
bool cc_hal_log_start(void);
void cc_hal_log_stop(void);
void cc_hal_log_get_status(cc_log_status_t *out);
bool cc_hal_log_marker(const char *label);
/** Listet Aufzeichnungen (Dateinamen) – Rückgabe: Anzahl. */
int  cc_hal_log_list(char names[][32], uint64_t *sizes, int max);

#ifdef __cplusplus
}
#endif
