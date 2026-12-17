/*
 * CarCanJar – plattformunabhängige CAN-Datentypen.
 * Wird von Firmware (ESP-IDF) und PC-Simulator gemeinsam genutzt.
 */
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Ein empfangener klassischer CAN-2.0-Frame (kein CAN-FD, TWAI kann kein FD). */
typedef struct {
    uint64_t ts_us;     /**< Zeitstempel in µs seit Start der Aufnahme/des Systems */
    uint32_t id;        /**< 11- oder 29-Bit-Identifier */
    uint8_t  dlc;       /**< Data Length Code 0..8 */
    uint8_t  flags;     /**< CC_FRAME_FLAG_* */
    uint8_t  data[8];
} cc_frame_t;

#define CC_FRAME_FLAG_EXT   0x01u  /**< Extended Frame (29 Bit) */
#define CC_FRAME_FLAG_RTR   0x02u  /**< Remote Frame */

/** Zähler/Statistik des CAN-Empfangs. */
typedef struct {
    bool     running;           /**< Treiber gestartet */
    bool     listen_only;       /**< Immer true in V0.1.0 */
    bool     simulated;         /**< true = Simulationsdaten (PC-Simulator) */
    uint32_t bitrate;           /**< bit/s */
    uint64_t rx_frames;         /**< empfangene Frames gesamt */
    uint64_t rx_std;            /**< davon Standard-Frames */
    uint64_t rx_ext;            /**< davon Extended-Frames */
    uint32_t frames_per_s;      /**< Frames in der letzten Sekunde */
    float    bus_load_pct;      /**< geschätzte Busauslastung (ohne Bitstuffing) */
    uint32_t unique_ids;        /**< Anzahl unterschiedlicher IDs in der Tabelle */
    uint32_t lost_hw;           /**< verlorene Frames im Treiber (rx_missed + rx_overrun) */
    uint32_t lost_queue;        /**< verlorene Frames im internen Ringpuffer (Logger/Anzeige zu langsam) */
    uint32_t bus_errors;        /**< Busfehlerzähler des Controllers */
    uint32_t rx_error_counter;  /**< REC des Controllers */
    const char *state_text;     /**< "Aktiv", "Gestoppt", "Bus-Off", ... */
} cc_can_stats_t;

/** Geschätzte Bitanzahl eines Frames ohne Bitstuffing (inkl. 3 Bit Interframe Space). */
static inline uint32_t cc_frame_bits(const cc_frame_t *f)
{
    /* Standard: SOF1+ID11+RTR1+IDE1+r0 1+DLC4+CRC15+CRCdel1+ACK2+EOF7+IFS3 = 47 + 8*n
     * Extended: zusätzlich SRR1+IDE1+ID18+r1 1 statt RTR/IDE -> 67 + 8*n
     * Quelle: ISO 11898-1 Frame-Aufbau; Bitstuffing (bis ~20 %) wird NICHT berücksichtigt. */
    uint32_t payload = (f->flags & CC_FRAME_FLAG_RTR) ? 0u : (uint32_t)f->dlc * 8u;
    return ((f->flags & CC_FRAME_FLAG_EXT) ? 67u : 47u) + payload;
}

#ifdef __cplusplus
}
#endif
