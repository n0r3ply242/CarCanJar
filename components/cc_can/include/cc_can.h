/*
 * CarCanJar – passiver CAN-Empfang (TWAI, Listen-only).
 *
 * Architektur (siehe docs/ARCHITECTURE.md):
 *   TWAI-ISR -> Treiber-Queue -> RX-Task (Core 0, hohe Prio) -> Ringpuffer (PSRAM, 8192 Frames)
 *                                                           -> Sniffer-Tabelle (Spinlock)
 *   Leser (Logger, USB-Stream, Anzeige) lesen unabhängig aus dem Ringpuffer.
 *   Ein langsamer Leser verliert Frames (gezählt), blockiert aber NIE den Empfang.
 *
 * Diese Komponente enthält absichtlich KEINE Sendefunktion. Der Controller läuft im
 * TWAI_MODE_LISTEN_ONLY: er sendet weder Daten noch ACK noch Error-Frames.
 */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"
#include "cc_can_types.h"
#include "cc_sniffer.h"

#ifdef __cplusplus
extern "C" {
#endif

#define CC_CAN_RING_SIZE 8192u   /* Zweierpotenz */

typedef struct {
    uint32_t rd;     /* nächster zu lesender Index (monoton) */
    uint32_t lost;   /* durch Überholen verlorene Frames */
} cc_can_reader_t;

esp_err_t cc_can_init(void);
/** Startet den Empfang im Listen-only-Modus mit der angegebenen Bitrate. */
esp_err_t cc_can_start(uint32_t bitrate);
esp_err_t cc_can_stop(void);
bool      cc_can_is_running(void);
bool      cc_can_bitrate_supported(uint32_t bitrate);

void     cc_can_get_stats(cc_can_stats_t *out);
uint32_t cc_can_copy_table(cc_sniff_entry_t *out, uint32_t max);
void     cc_can_reset_table(void);
uint32_t cc_can_copy_recent(cc_frame_t *out, uint32_t max);

/** Leser ab "jetzt" anmelden. */
void     cc_can_reader_attach(cc_can_reader_t *r);
/** Bis zu max Frames lesen (nicht blockierend). */
uint32_t cc_can_reader_read(cc_can_reader_t *r, cc_frame_t *out, uint32_t max);
/** Verlorene Frames aller Leser melden (für die Statistik). */
void     cc_can_report_reader_loss(uint32_t n);

#ifdef __cplusplus
}
#endif
