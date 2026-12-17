/*
 * CarCanJar – Sniffer-Tabelle (eine Zeile pro CAN-ID).
 * Reine Datenstruktur ohne Threading; der Aufrufer schützt sie (Firmware: Spinlock).
 */
#pragma once
#include "cc_can_types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define CC_SNIFFER_MAX_IDS 512

typedef struct {
    uint32_t id;
    uint8_t  flags;
    uint8_t  dlc;
    uint8_t  data[8];
    uint8_t  changed_mask;   /**< Bit n = Byte n hat sich beim letzten Frame geändert */
    uint64_t last_ts_us;
    uint64_t last_change_us[8]; /**< pro Byte: Zeitpunkt der letzten Änderung */
    uint32_t count;
    uint32_t period_us;      /**< gleitender Mittelwert des Abstands */
    uint32_t count_window;   /**< Frames im aktuellen 1-s-Fenster */
    uint32_t rate_hz;        /**< Frames pro Sekunde (letztes Fenster) */
} cc_sniff_entry_t;

typedef struct {
    cc_sniff_entry_t e[CC_SNIFFER_MAX_IDS];
    uint32_t n;
    uint32_t overflow;       /**< IDs, die nicht mehr in die Tabelle passten */
} cc_sniffer_table_t;

void cc_sniffer_reset(cc_sniffer_table_t *t);
/** Frame einsortieren. Gibt den Eintrag zurück (oder NULL bei voller Tabelle). */
cc_sniff_entry_t *cc_sniffer_update(cc_sniffer_table_t *t, const cc_frame_t *f);
/** Einmal pro Sekunde aufrufen: berechnet rate_hz. */
void cc_sniffer_tick_1s(cc_sniffer_table_t *t);
/** Sortiert nach ID (aufsteigend) – für die Anzeige. */
void cc_sniffer_sort_by_id(cc_sniff_entry_t *e, uint32_t n);

/** ID-Filter: leere Zeichenkette = alles. Hex-Präfix, z. B. "18F" oder "0x7E8". */
bool cc_id_matches_filter(uint32_t id, const char *filter);

#ifdef __cplusplus
}
#endif
