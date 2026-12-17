/*
 * CarCanJar – Export im SavvyCAN-"GVRET"-CSV-Format (native CSV).
 * Format exakt nach SavvyCAN framefileio.cpp (saveNativeCSVFile / nativeCSVRow):
 *   Kopf:  "Time Stamp,ID,Extended,Dir,Bus,LEN,D1,D2,D3,D4,D5,D6,D7,D8"
 *   Zeile: <µs>,<ID 8-stellig HEX>,<true|false>,Rx,<Bus>,<LEN>,<8 Bytes HEX>,
 * Quelle: https://github.com/collin80/SavvyCAN (MIT)
 */
#pragma once
#include "cc_can_types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define CC_SAVVYCAN_HEADER "Time Stamp,ID,Extended,Dir,Bus,LEN,D1,D2,D3,D4,D5,D6,D7,D8\n"
#define CC_SAVVYCAN_ROW_MAX 96

/** Formatiert eine Zeile inkl. '\n'. Rückgabe: Länge. */
int cc_savvycan_format_row(char *buf, size_t len, const cc_frame_t *f, int bus);

#ifdef __cplusplus
}
#endif
