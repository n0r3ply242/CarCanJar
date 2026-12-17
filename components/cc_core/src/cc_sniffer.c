#include "cc_sniffer.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>

void cc_sniffer_reset(cc_sniffer_table_t *t)
{
    memset(t, 0, sizeof(*t));
}

static int find_idx(const cc_sniffer_table_t *t, uint32_t id, uint8_t ext)
{
    /* Lineare Suche – bei <=512 IDs schnell genug (getestet im Simulator).
     * TODO V0.2: Hash-Index, falls Busse mit sehr vielen IDs auftreten. */
    for (uint32_t i = 0; i < t->n; i++) {
        if (t->e[i].id == id && (t->e[i].flags & CC_FRAME_FLAG_EXT) == ext) {
            return (int)i;
        }
    }
    return -1;
}

cc_sniff_entry_t *cc_sniffer_update(cc_sniffer_table_t *t, const cc_frame_t *f)
{
    uint8_t ext = f->flags & CC_FRAME_FLAG_EXT;
    int i = find_idx(t, f->id, ext);
    cc_sniff_entry_t *e;
    if (i < 0) {
        if (t->n >= CC_SNIFFER_MAX_IDS) {
            t->overflow++;
            return NULL;
        }
        e = &t->e[t->n++];
        memset(e, 0, sizeof(*e));
        e->id = f->id;
        e->flags = f->flags;
        e->dlc = f->dlc;
        memcpy(e->data, f->data, 8);
        e->changed_mask = 0;
        e->last_ts_us = f->ts_us;
        e->count = 1;
        e->count_window = 1;
        return e;
    }
    e = &t->e[i];
    uint8_t mask = 0;
    for (int b = 0; b < 8; b++) {
        if (b < f->dlc && (b >= e->dlc || e->data[b] != f->data[b])) {
            mask |= (uint8_t)(1u << b);
            e->last_change_us[b] = f->ts_us;
        }
    }
    if (f->ts_us > e->last_ts_us) {
        uint32_t d = (uint32_t)(f->ts_us - e->last_ts_us);
        e->period_us = e->period_us ? (e->period_us * 7u + d) / 8u : d;
    }
    e->changed_mask = mask;
    e->flags = f->flags;
    e->dlc = f->dlc;
    memcpy(e->data, f->data, 8);
    e->last_ts_us = f->ts_us;
    e->count++;
    e->count_window++;
    return e;
}

void cc_sniffer_tick_1s(cc_sniffer_table_t *t)
{
    for (uint32_t i = 0; i < t->n; i++) {
        t->e[i].rate_hz = t->e[i].count_window;
        t->e[i].count_window = 0;
    }
}

static int cmp_id(const void *a, const void *b)
{
    const cc_sniff_entry_t *x = a, *y = b;
    if ((x->flags & CC_FRAME_FLAG_EXT) != (y->flags & CC_FRAME_FLAG_EXT)) {
        return (x->flags & CC_FRAME_FLAG_EXT) ? 1 : -1;
    }
    return (x->id > y->id) - (x->id < y->id);
}

void cc_sniffer_sort_by_id(cc_sniff_entry_t *e, uint32_t n)
{
    qsort(e, n, sizeof(*e), cmp_id);
}

bool cc_id_matches_filter(uint32_t id, const char *filter)
{
    if (filter == NULL || filter[0] == '\0') {
        return true;
    }
    const char *p = filter;
    if (p[0] == '0' && (p[1] == 'x' || p[1] == 'X')) {
        p += 2;
    }
    char hex[12];
    snprintf(hex, sizeof(hex), "%X", (unsigned)id);
    /* Präfixvergleich ohne führende Nullen des Filters */
    while (*p == '0' && p[1] != '\0') {
        p++;
    }
    size_t n = strlen(p);
    if (n == 0 || n > strlen(hex)) {
        return false;
    }
    for (size_t i = 0; i < n; i++) {
        if (toupper((unsigned char)p[i]) != hex[i]) {
            return false;
        }
    }
    return true;
}
