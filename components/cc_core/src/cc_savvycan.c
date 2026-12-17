#include "cc_savvycan.h"
#include <stdio.h>
#include <inttypes.h>

int cc_savvycan_format_row(char *buf, size_t len, const cc_frame_t *f, int bus)
{
    static const char hx[] = "0123456789ABCDEF";
    int n = snprintf(buf, len, "%" PRIu64 ",%08" PRIX32 ",%s,Rx,%d,%u,",
                     f->ts_us, f->id, (f->flags & CC_FRAME_FLAG_EXT) ? "true" : "false",
                     bus, (unsigned)f->dlc);
    if (n < 0 || (size_t)n + 8 * 3 + 2 > len) {
        return -1;
    }
    /* SavvyCAN schreibt bei klassischem CAN immer 8 Datenspalten, fehlende als "00". */
    for (int i = 0; i < 8; i++) {
        uint8_t b = (i < f->dlc) ? f->data[i] : 0;
        buf[n++] = hx[b >> 4];
        buf[n++] = hx[b & 0xF];
        buf[n++] = ',';
    }
    buf[n++] = '\n';
    buf[n] = '\0';
    return n;
}
