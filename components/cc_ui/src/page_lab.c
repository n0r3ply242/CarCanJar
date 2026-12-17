/* Signal-Labor (Untermenü des CAN-Sniffers) – Referenz/Ereignis/Differenz */
#include "cc_ui_priv.h"
#include "cc_lab.h"
#include <stdio.h>
#include <inttypes.h>

typedef enum { LAB_IDLE, LAB_REF, LAB_REF_DONE, LAB_EVT, LAB_DONE } lab_state_t;

static struct {
    lab_state_t st;
    cc_lab_t lab;
    lv_obj_t *l_step, *btn, *list;
    cc_sniff_entry_t *ref_buf;
    cc_sniff_entry_t *scratch;
} L;

static uint64_t now_us(void)
{
    /* "Jetzt" = jüngster Zeitstempel der Tabelle (gleiche Zeitbasis wie die Frames) */
    uint32_t n = cc_hal_can_get_table(L.scratch, CC_SNIFFER_MAX_IDS);
    uint64_t t = 0;
    for (uint32_t i = 0; i < n; i++) if (L.scratch[i].last_ts_us > t) t = L.scratch[i].last_ts_us;
    return t;
}

static void show_results(void)
{
    lv_obj_clean(L.list);
    char b[160];
    if (L.lab.res_n == 0) {
        cc_notice(L.list, CC_ICON_INFO, "Keine Kandidaten gefunden. Ereignis länger/deutlicher auslösen oder Referenz wiederholen.", false);
        return;
    }
    for (uint32_t i = 0; i < L.lab.res_n; i++) {
        const cc_lab_result_t *r = &L.lab.res[i];
        int o = snprintf(b, sizeof(b), (r->flags & CC_FRAME_FLAG_EXT) ? "%08" PRIX32 : "%03" PRIX32, r->id);
        if (r->new_id) {
            snprintf(b + o, sizeof(b) - o, "   neue ID (nur im Ereignis)   %" PRIu32 " Hz", r->rate_hz);
        } else {
            for (int k = 0; k < 8; k++) {
                if (r->byte_mask & (1u << k)) {
                    o += snprintf(b + o, sizeof(b) - o, "   B%d: %02X\xE2\x86\x92%02X", k, r->ref_data[k], r->evt_data[k]);
                    if (o >= (int)sizeof(b) - 16) break;
                }
            }
        }
        lv_obj_t *l = cc_label(L.list, &cc_font_18, CC_COL_TEXT, b);
        lv_obj_set_width(l, lv_pct(100));
    }
}

static void step_cb(lv_event_t *e)
{
    (void)e;
    switch (L.st) {
    case LAB_IDLE:
    case LAB_DONE:
        L.lab.ref_start_us = now_us();
        L.st = LAB_REF;
        lv_label_set_text(L.l_step, "Schritt 1/2: Referenz läuft – Ereignis NICHT auslösen. Nach einigen Sekunden beenden.");
        cc_button_set(L.btn, CC_ICON_STOP, "Referenz beenden", true);
        break;
    case LAB_REF:
        L.lab.ref_end_us = now_us();
        L.lab.ref = L.ref_buf;
        L.lab.ref_n = cc_hal_can_get_table(L.ref_buf, CC_SNIFFER_MAX_IDS);
        L.st = LAB_REF_DONE;
        lv_label_set_text_fmt(L.l_step, "Referenz gespeichert (%" PRIu32 " IDs). Schritt 2/2: Ereignisaufnahme starten und Ereignis auslösen.", L.lab.ref_n);
        cc_button_set(L.btn, CC_ICON_REC, "Ereignis aufnehmen", true);
        break;
    case LAB_REF_DONE:
        L.lab.evt_start_us = now_us();
        L.st = LAB_EVT;
        lv_label_set_text(L.l_step, "Ereignisaufnahme läuft – jetzt Ereignis auslösen (z. B. Taster), dann beenden.");
        cc_button_set(L.btn, CC_ICON_STOP, "Ereignis beenden", true);
        break;
    case LAB_EVT: {
        L.lab.evt_end_us = now_us();
        uint32_t n = cc_hal_can_get_table(L.scratch, CC_SNIFFER_MAX_IDS);
        cc_lab_analyze(&L.lab, L.scratch, n);
        L.st = LAB_DONE;
        lv_label_set_text_fmt(L.l_step, "Differenzanalyse: %" PRIu32 " Kandidaten, %" PRIu32 " veränderliche Bytes der Referenz ausgeschlossen (Zähler/Prüfsummen/Messwerte).",
                              L.lab.res_n, L.lab.noisy_bytes);
        cc_button_set(L.btn, CC_ICON_RESET, "Neue Analyse", false);
        show_results();
        break;
    }
    }
}

void page_lab_create(lv_obj_t *c)
{
    if (!L.ref_buf) {
        L.ref_buf = lv_malloc(sizeof(cc_sniff_entry_t) * CC_SNIFFER_MAX_IDS);
        L.scratch = lv_malloc(sizeof(cc_sniff_entry_t) * CC_SNIFFER_MAX_IDS);
    }
    L.st = LAB_IDLE;
    lv_obj_t *card = cc_card(c, 776, 96);
    lv_obj_set_pos(card, 12, 10);
    L.l_step = cc_label(card, &cc_font_18, CC_COL_TEXT,
        "Gezielte Ereignisanalyse: 1. Referenz ohne Ereignis, 2. Aufnahme mit Ereignis, 3. automatische Differenz.");
    lv_obj_set_width(L.l_step, 490);
    lv_label_set_long_mode(L.l_step, LV_LABEL_LONG_MODE_WRAP);
    L.btn = cc_button(card, CC_ICON_PLAY, "Referenz starten", true, step_cb, NULL);
    lv_obj_set_width(L.btn, 240);
    lv_obj_align(L.btn, LV_ALIGN_RIGHT_MID, 0, 0);

    L.list = lv_obj_create(c);
    lv_obj_set_size(L.list, 446, 290);
    lv_obj_set_pos(L.list, 12, 116);
    lv_obj_set_style_bg_color(L.list, CC_COL_SURFACE, 0);
    lv_obj_set_style_border_color(L.list, CC_COL_BORDER, 0);
    lv_obj_set_style_radius(L.list, 10, 0);
    lv_obj_set_flex_flow(L.list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(L.list, 6, 0);
    cc_label(L.list, &cc_font_14, CC_COL_TEXT2, "Ergebnisse erscheinen hier (ID, Byte, Referenz \xE2\x86\x92 Ereignis).");

    lv_obj_t *col = lv_obj_create(c);
    lv_obj_set_size(col, 334, 290);
    lv_obj_set_pos(col, 466, 116);
    lv_obj_set_style_bg_opa(col, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(col, 0, 0);
    lv_obj_set_style_pad_all(col, 0, 0);
    lv_obj_set_style_pad_row(col, 6, 0);
    lv_obj_set_flex_flow(col, LV_FLEX_FLOW_COLUMN);
    cc_feature_row(col, CC_ICON_SEARCH, "Differenz", CC_FEAT_OK, NULL);
    cc_feature_row(col, CC_ICON_BOOK, "Benennen", CC_FEAT_PLANNED, NULL);
    cc_feature_row(col, CC_ICON_EXPORT, "Import/Export", CC_FEAT_PLANNED, NULL);
    cc_feature_row(col, CC_ICON_EXCHANGE, "Replay", CC_FEAT_DISABLED, "nur isolierter Prüfstand");
    cc_notice(col, CC_ICON_SHIELD, "Statusmeldung vs. Steuerbefehl wird erst nach Benennung unterschieden. Replay nur am isolierten Prüfstand.", true);
}
