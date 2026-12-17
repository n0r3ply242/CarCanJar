#include "cc_lab.h"
#include <string.h>

static const cc_sniff_entry_t *find(const cc_sniff_entry_t *e, uint32_t n, uint32_t id, uint8_t flags)
{
    for (uint32_t i = 0; i < n; i++) {
        if (e[i].id == id && (e[i].flags & CC_FRAME_FLAG_EXT) == (flags & CC_FRAME_FLAG_EXT)) {
            return &e[i];
        }
    }
    return NULL;
}

void cc_lab_analyze(cc_lab_t *lab, const cc_sniff_entry_t *evt, uint32_t evt_n)
{
    lab->res_n = 0;
    lab->noisy_bytes = 0;
    for (uint32_t i = 0; i < lab->ref_n; i++) {
        for (int b = 0; b < 8; b++) {
            if (lab->ref[i].last_change_us[b] != 0 && lab->ref[i].last_change_us[b] >= lab->ref_start_us) {
                lab->noisy_bytes++;
            }
        }
    }
    for (uint32_t i = 0; i < evt_n && lab->res_n < CC_LAB_MAX_RESULTS; i++) {
        const cc_sniff_entry_t *e = &evt[i];
        if (e->last_ts_us < lab->evt_start_us) {
            continue; /* im Ereignisfenster nicht gesendet */
        }
        const cc_sniff_entry_t *r = find(lab->ref, lab->ref_n, e->id, e->flags);
        cc_lab_result_t out = { .id = e->id, .flags = e->flags, .rate_hz = e->rate_hz };
        memcpy(out.evt_data, e->data, 8);
        if (!r) {
            /* nur dann "neu", wenn die ID auch vor der Referenz nicht existierte */
            out.new_id = true;
            out.byte_mask = 0;
        } else {
            memcpy(out.ref_data, r->data, 8);
            for (int b = 0; b < 8 && b < e->dlc; b++) {
                /* last_change_us == 0 bedeutet: Byte hat sich nie geändert */
                bool noisy = r->last_change_us[b] != 0 && r->last_change_us[b] >= lab->ref_start_us;
                bool changed = (e->last_change_us[b] != 0 && e->last_change_us[b] >= lab->evt_start_us) ||
                               e->data[b] != r->data[b];
                if (changed && !noisy) {
                    out.byte_mask |= (uint8_t)(1u << b);
                }
            }
        }
        if (out.new_id || out.byte_mask) {
            lab->res[lab->res_n++] = out;
        }
    }
}
