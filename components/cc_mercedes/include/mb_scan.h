#pragma once
#include "obd.h"
#include "cc_can_types.h"
#include "mb_xxl.h"

typedef enum { RATE_PENDING, RATE_SILENT, RATE_WEAK, RATE_CONFLICT, RATE_ERROR,
               RATE_UNSUPPORTED, RATE_AUTO, RATE_MANUAL, RATE_PASSIVE } mb_decision;
#define MB_IDS 512
#define MB_REPORT_CAP (480u*1024u)
typedef enum { MB_UNTESTED, MB_UNSUPPORTED, MB_SILENT, MB_OBSERVED, MB_ERROR, MB_ABORTED } mb_status;
typedef struct { uint32_t id, count; uint8_t flags, dlc, window, data[8]; } mb_id;
typedef struct {
    uint32_t rate, frames, lost, errors, overflow, n;
    unsigned windows, window_frames[MB_WINDOWS], window_ids[MB_WINDOWS];
    bool obd_seen;
    mb_status status;
    mb_id ids[MB_IDS];
} mb_passive;
typedef struct {
    mb_passive passive[MB_RATES];
    obd_scan obd;
    xxl_plan xxl;
    unsigned id, phase;
    uint32_t active_rate, duration_ms;
    bool complete, aborted;
    uint32_t manual_rate, selected_rate;
    mb_decision decision;
    unsigned active_errors;
    bool bus_off;
    char timestamp[88];
    const char *fault;
} mb_scan;
extern const uint32_t mb_rates[MB_RATES];
void mb_capture(mb_passive *p, const cc_frame_t *f);
uint32_t mb_select_rate(mb_scan *s);
const char *mb_reason(mb_decision d);
size_t mb_json(const mb_scan *s,char *out,size_t cap);
