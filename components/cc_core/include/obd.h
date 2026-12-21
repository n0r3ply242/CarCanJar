#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

enum { STORED, PENDING, PERMANENT, VIN, MIL, FREEZE, TEMP, RPM, SPEED, PID00, PID20, PID40, LIVE_TEMP, LIVE_RPM, LIVE_SPEED, QUERIES };
typedef struct {
    uint8_t bytes[512], seq, nrc;
    unsigned used, need;
    uint32_t first_ms;
    uint8_t last_frame[8], last_dlc;
    bool seen;
    bool bad, pending;
} obd_reply;
typedef struct {
    obd_reply replies[QUERIES][8];
    unsigned attempted;
    uint32_t sent_mask;
    const char *fault;
} obd_scan;
bool obd_request(unsigned q, uint8_t data[8]);
/* True only when a validated first frame needs a flow-control reply. */
bool obd_feed(obd_reply *r, unsigned q, const uint8_t *d, unsigned dlc);
bool obd_valid(const obd_reply *r, unsigned q);
size_t obd_text(const obd_scan *scan, char *out, size_t cap);

