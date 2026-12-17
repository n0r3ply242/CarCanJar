/*
 * CarCanJar – Signal-Labor: Differenzanalyse Referenz vs. Ereignis.
 *
 * Verfahren:
 *  1. Referenzaufnahme (Ereignis NICHT auslösen): Bytes, die sich hier ändern, gelten als
 *     "Rauschen" (Zähler, Prüfsummen, laufende Messwerte).
 *  2. Ereignisaufnahme (Ereignis auslösen, z. B. Taster drücken).
 *  3. Kandidaten = Bytes, die sich im Ereignisfenster geändert haben, in der Referenz aber nicht,
 *     sowie IDs, die nur im Ereignisfenster auftreten.
 * Grundlage sind Snapshots der Sniffer-Tabelle (last_change_us je Byte).
 */
#pragma once
#include "cc_sniffer.h"

#ifdef __cplusplus
extern "C" {
#endif

#define CC_LAB_MAX_RESULTS 64

typedef struct {
    uint32_t id;
    uint8_t  flags;
    uint8_t  byte_mask;     /**< Kandidaten-Bytes */
    bool     new_id;        /**< ID nur im Ereignisfenster gesehen */
    uint8_t  ref_data[8];
    uint8_t  evt_data[8];
    uint32_t rate_hz;
} cc_lab_result_t;

typedef struct {
    uint64_t ref_start_us, ref_end_us, evt_start_us, evt_end_us;
    uint32_t ref_n;
    cc_sniff_entry_t *ref;     /**< Snapshot am Ende der Referenz (vom Aufrufer bereitgestellt) */
    cc_lab_result_t res[CC_LAB_MAX_RESULTS];
    uint32_t res_n;
    uint32_t noisy_bytes;      /**< in der Referenz veränderliche Bytes (ausgeschlossen) */
} cc_lab_t;

/** Analyse: evt = Snapshot am Ende der Ereignisaufnahme. */
void cc_lab_analyze(cc_lab_t *lab, const cc_sniff_entry_t *evt, uint32_t evt_n);

#ifdef __cplusplus
}
#endif
