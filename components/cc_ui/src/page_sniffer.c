/*
 * CAN-Sniffer – passiver Live-Mitschnitt.
 * Die Anzeige liest nur Kopien (Snapshot) aus dem CAN-Kern; der Empfang läuft unabhängig
 * auf Core 0 weiter und wird durch die Displayaktualisierung nicht blockiert.
 */
#include "cc_ui_priv.h"
#include <stdio.h>
#include <string.h>
#include <inttypes.h>

#define MAX_HIST_ROWS 40
#define MAX_ID_ROWS   200
#define REFRESH_MS    250
#define HILITE_US     1000000ull   /* Byte gilt 1 s lang als "geändert" */

typedef enum { MODE_HIST = 0, MODE_IDS } view_mode_t;

static struct {
    lv_obj_t *table, *ta, *kb, *dd_type, *cb_hl, *seg;
    lv_obj_t *btn_pause, *btn_rec;
    lv_obj_t *l_rec, *l_rec2, *bar_load, *l_load, *l_msgs, *l_fps, *l_ids, *l_lost, *l_state;
    lv_timer_t *timer;
    view_mode_t mode;
    bool paused;
    uint8_t mask[MAX_ID_ROWS + 1];   /* Hervorhebung je Tabellenzeile */
    cc_sniff_entry_t *ent;
    cc_frame_t *frames;
} S;

/* ---------- Tabelle: Hervorhebung über Draw-Task-Event ---------- */
static void table_draw_cb(lv_event_t *e)
{
    lv_draw_task_t *t = lv_event_get_draw_task(e);
    lv_draw_dsc_base_t *base = lv_draw_task_get_draw_dsc(t);
    if (base->part != LV_PART_ITEMS) {
        return;
    }
    uint32_t row = base->id1, col = base->id2;
    if (row == 0) {
        if (lv_draw_task_get_type(t) == LV_DRAW_TASK_TYPE_FILL) {
            lv_draw_fill_dsc_t *f = lv_draw_task_get_fill_dsc(t);
            if (f) f->color = CC_COL_SURFACE2;
        } else if (lv_draw_task_get_type(t) == LV_DRAW_TASK_TYPE_LABEL) {
            lv_draw_label_dsc_t *l = lv_draw_task_get_label_dsc(t);
            if (l) l->color = CC_COL_TEXT2;
        }
        return;
    }
    uint32_t first_byte_col = (S.mode == MODE_HIST) ? 4 : 3;
    if (col >= first_byte_col && col < first_byte_col + 8 && row <= MAX_ID_ROWS &&
        lv_obj_has_state(S.cb_hl, LV_STATE_CHECKED) &&
        (S.mask[row] & (1u << (col - first_byte_col)))) {
        if (lv_draw_task_get_type(t) == LV_DRAW_TASK_TYPE_LABEL) {
            lv_draw_label_dsc_t *l = lv_draw_task_get_label_dsc(t);
            if (l) l->color = CC_COL_ACCENT;
        } else if (lv_draw_task_get_type(t) == LV_DRAW_TASK_TYPE_FILL) {
            lv_draw_fill_dsc_t *f = lv_draw_task_get_fill_dsc(t);
            if (f) f->color = lv_color_hex(0x2A0E0E);
        }
    }
}

static void setup_columns(void)
{
    lv_obj_t *t = S.table;
    if (S.mode == MODE_HIST) {
        lv_table_set_column_count(t, 12);
        static const char *h[] = { "Zeit (s)", "CAN-ID", "Typ", "DLC" };
        static const int w[] = { 86, 92, 44, 52 };
        for (int i = 0; i < 4; i++) {
            lv_table_set_column_width(t, i, w[i]);
            lv_table_set_cell_value(t, 0, i, h[i]);
        }
        for (int i = 0; i < 8; i++) {
            lv_table_set_column_width(t, 4 + i, 36);
            lv_table_set_cell_value_fmt(t, 0, 4 + i, "B%d", i);
        }
    } else {
        lv_table_set_column_count(t, 12);
        static const char *h[] = { "CAN-ID", "Typ", "DLC" };
        static const int w[] = { 92, 44, 52 };
        for (int i = 0; i < 3; i++) {
            lv_table_set_column_width(t, i, w[i]);
            lv_table_set_cell_value(t, 0, i, h[i]);
        }
        for (int i = 0; i < 8; i++) {
            lv_table_set_column_width(t, 3 + i, 36);
            lv_table_set_cell_value_fmt(t, 0, 3 + i, "B%d", i);
        }
        lv_table_set_column_width(t, 11, 56);
        lv_table_set_cell_value(t, 0, 11, "Hz");
    }
    lv_table_set_row_count(t, 1);
}

static bool type_ok(uint8_t flags)
{
    uint32_t sel = lv_dropdown_get_selected(S.dd_type);
    bool ext = flags & CC_FRAME_FLAG_EXT;
    return sel == 0 || (sel == 1 && !ext) || (sel == 2 && ext);
}

static void fmt_id(char *b, size_t n, uint32_t id, uint8_t flags)
{
    if (flags & CC_FRAME_FLAG_EXT) snprintf(b, n, "%08" PRIX32, id);
    else snprintf(b, n, "%03" PRIX32, id);
}

static void fill_bytes(uint32_t row, uint32_t col0, const uint8_t *d, uint8_t dlc, uint8_t flags)
{
    char b[4];
    for (int i = 0; i < 8; i++) {
        if (flags & CC_FRAME_FLAG_RTR) {
            lv_table_set_cell_value(S.table, row, col0 + i, i == 0 ? "RTR" : "");
        } else if (i < dlc) {
            snprintf(b, sizeof(b), "%02X", d[i]);
            lv_table_set_cell_value(S.table, row, col0 + i, b);
        } else {
            lv_table_set_cell_value(S.table, row, col0 + i, "");
        }
    }
}

static void update_table(void)
{
    const char *filter = lv_textarea_get_text(S.ta);
    char b[16];
    uint32_t row = 1;
    if (S.mode == MODE_HIST) {
        uint32_t n = cc_hal_can_get_recent(S.frames, 256);
        for (uint32_t i = 0; i < n && row <= MAX_HIST_ROWS; i++) {
            const cc_frame_t *f = &S.frames[i];
            if (!type_ok(f->flags) || !cc_id_matches_filter(f->id, filter)) continue;
            /* geänderte Bytes ggü. vorherigem Frame derselben ID (in der Liste weiter hinten) */
            uint8_t m = 0;
            for (uint32_t j = i + 1; j < n; j++) {
                if (S.frames[j].id == f->id && (S.frames[j].flags & CC_FRAME_FLAG_EXT) == (f->flags & CC_FRAME_FLAG_EXT)) {
                    for (int k = 0; k < f->dlc; k++) {
                        if (k >= S.frames[j].dlc || S.frames[j].data[k] != f->data[k]) m |= (uint8_t)(1u << k);
                    }
                    break;
                }
            }
            S.mask[row] = m;
            lv_table_set_cell_value_fmt(S.table, row, 0, "%" PRIu32 ".%03" PRIu32,
                                        (uint32_t)(f->ts_us / 1000000ull), (uint32_t)((f->ts_us / 1000ull) % 1000ull));
            fmt_id(b, sizeof(b), f->id, f->flags);
            lv_table_set_cell_value(S.table, row, 1, b);
            lv_table_set_cell_value(S.table, row, 2, (f->flags & CC_FRAME_FLAG_EXT) ? "Ext" : "Std");
            lv_table_set_cell_value_fmt(S.table, row, 3, "%u", f->dlc);
            fill_bytes(row, 4, f->data, f->dlc, f->flags);
            row++;
        }
    } else {
        uint32_t n = cc_hal_can_get_table(S.ent, CC_SNIFFER_MAX_IDS);
        uint64_t now = 0;
        for (uint32_t i = 0; i < n; i++) if (S.ent[i].last_ts_us > now) now = S.ent[i].last_ts_us;
        for (uint32_t i = 0; i < n && row <= MAX_ID_ROWS; i++) {
            const cc_sniff_entry_t *e = &S.ent[i];
            if (!type_ok(e->flags) || !cc_id_matches_filter(e->id, filter)) continue;
            uint8_t m = 0;
            for (int k = 0; k < 8; k++) {
                if (e->last_change_us[k] && now - e->last_change_us[k] < HILITE_US) m |= (uint8_t)(1u << k);
            }
            S.mask[row] = m;
            fmt_id(b, sizeof(b), e->id, e->flags);
            lv_table_set_cell_value(S.table, row, 0, b);
            lv_table_set_cell_value(S.table, row, 1, (e->flags & CC_FRAME_FLAG_EXT) ? "Ext" : "Std");
            lv_table_set_cell_value_fmt(S.table, row, 2, "%u", e->dlc);
            fill_bytes(row, 3, e->data, e->dlc, e->flags);
            lv_table_set_cell_value_fmt(S.table, row, 11, "%" PRIu32, e->rate_hz);
            row++;
        }
    }
    lv_table_set_row_count(S.table, row);
}

static void update_side(void)
{
    char a[32], b[32];
    cc_can_stats_t st;
    cc_hal_can_get_stats(&st);
    cc_format_thousands(a, sizeof(a), st.rx_frames);
    lv_label_set_text(S.l_msgs, a);
    lv_label_set_text_fmt(S.l_fps, "%" PRIu32, st.frames_per_s);
    lv_label_set_text_fmt(S.l_ids, "%" PRIu32, st.unique_ids);
    lv_label_set_text_fmt(S.l_lost, "%" PRIu32, st.lost_hw + st.lost_queue);
    lv_obj_set_style_text_color(S.l_lost, (st.lost_hw + st.lost_queue) ? CC_COL_ACCENT : CC_COL_TEXT, 0);
    int load10 = (int)(st.bus_load_pct * 10.0f + 0.5f);
    lv_label_set_text_fmt(S.l_load, "%d,%d %%", load10 / 10, load10 % 10);
    lv_bar_set_value(S.bar_load, load10 > 1000 ? 100 : load10 / 10, LV_ANIM_OFF);
    lv_label_set_text_fmt(S.l_state, "%s \xE2\x80\xA2 %lu kbit/s", st.state_text ? st.state_text : "-",
                          (unsigned long)(st.bitrate / 1000));

    cc_log_status_t ls;
    cc_hal_log_get_status(&ls);
    if (ls.active) {
        cc_format_bytes(b, sizeof(b), ls.bytes);
        lv_label_set_text(S.l_rec, "#DC2626 " CC_ICON_REC "# Aufzeichnung AKTIV");
        lv_label_set_text_fmt(S.l_rec2, "%02lu:%02lu:%02lu  |  %s",
                              (unsigned long)(ls.duration_s / 3600), (unsigned long)(ls.duration_s / 60 % 60),
                              (unsigned long)(ls.duration_s % 60), b);
        cc_button_set(S.btn_rec, CC_ICON_STOP, "Stopp", true);
    } else {
        lv_label_set_text(S.l_rec, CC_ICON_REC " Aufzeichnung aus");
        cc_sd_info_t sd;
        cc_hal_sd_get_info(&sd);
        lv_label_set_text(S.l_rec2, sd.mounted ? "SD bereit" : "Keine SD-Karte");
        cc_button_set(S.btn_rec, CC_ICON_REC, "Aufnahme", false);
    }
}

static void timer_cb(lv_timer_t *t)
{
    (void)t;
    if (!S.paused) {
        update_table();
    }
    update_side();
}

static void pause_cb(lv_event_t *e)
{
    (void)e;
    S.paused = !S.paused;
    cc_hal_can_set_paused(S.paused);
    cc_button_set(S.btn_pause, S.paused ? CC_ICON_PLAY : CC_ICON_PAUSE, S.paused ? "Weiter" : "Pause", S.paused);
}

static void rec_cb(lv_event_t *e)
{
    (void)e;
    cc_log_status_t ls;
    cc_hal_log_get_status(&ls);
    if (ls.active) cc_hal_log_stop();
    else cc_hal_log_start();
    update_side();
}

static void marker_cb(lv_event_t *e)
{
    (void)e;
    cc_hal_log_marker("Marker");
}

static void reset_cb(lv_event_t *e)
{
    (void)e;
    cc_hal_can_reset_table();
    update_table();
}

static void lab_cb(lv_event_t *e)
{
    (void)e;
    cc_ui_show(CC_PAGE_LAB);
}

static void mode_cb(lv_event_t *e)
{
    (void)e;
    S.mode = lv_buttonmatrix_get_selected_button(S.seg) == 1 ? MODE_IDS : MODE_HIST;
    setup_columns();
    update_table();
}

static void filter_changed_cb(lv_event_t *e)
{
    (void)e;
    update_table();
}

static const char *const s_hex_map[] = {
    "1", "2", "3", "4", "5", "6", "7", "8", "\n",
    "9", "0", "A", "B", "C", "D", "E", "F", "\n",
    LV_SYMBOL_BACKSPACE, LV_SYMBOL_CLOSE, LV_SYMBOL_OK, ""
};
static const lv_buttonmatrix_ctrl_t s_hex_ctrl[] = {
    1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1,
    2, 2, 2
};

static void kb_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_READY || code == LV_EVENT_CANCEL) {
        lv_obj_add_flag(S.kb, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_state(S.ta, LV_STATE_FOCUSED);
    }
}

static void ta_focus_cb(lv_event_t *e)
{
    (void)e;
    lv_obj_remove_flag(S.kb, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(S.kb);
}

static lv_obj_t *stat_row(lv_obj_t *parent, const char *icon, const char *name)
{
    lv_obj_t *r = lv_obj_create(parent);
    lv_obj_set_size(r, lv_pct(100), 25);
    lv_obj_set_style_bg_opa(r, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(r, 0, 0);
    lv_obj_set_style_pad_all(r, 0, 0);
    lv_obj_remove_flag(r, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *l = cc_label(r, &cc_font_14, CC_COL_TEXT2, "");
    lv_label_set_text_fmt(l, "%s  %s", icon, name);
    lv_obj_align(l, LV_ALIGN_LEFT_MID, 0, 0);
    lv_obj_t *v = cc_label(r, &cc_font_18, CC_COL_TEXT, "0");
    lv_obj_align(v, LV_ALIGN_RIGHT_MID, 0, 0);
    return v;
}

void page_sniffer_create(lv_obj_t *c)
{
    memset(&S, 0, sizeof(S));
    S.ent = lv_malloc(sizeof(cc_sniff_entry_t) * CC_SNIFFER_MAX_IDS);
    S.frames = lv_malloc(sizeof(cc_frame_t) * 256);
    S.paused = cc_hal_can_is_paused();

    /* --- Werkzeugleiste --- */
    S.seg = lv_buttonmatrix_create(c);
    static const char *seg_map[] = { "Verlauf", "IDs", "" };
    lv_buttonmatrix_set_map(S.seg, seg_map);
    lv_buttonmatrix_set_one_checked(S.seg, true);
    lv_buttonmatrix_set_button_ctrl_all(S.seg, LV_BUTTONMATRIX_CTRL_CHECKABLE);
    lv_buttonmatrix_set_button_ctrl(S.seg, 1, LV_BUTTONMATRIX_CTRL_CHECKED);
    S.mode = MODE_IDS;
    lv_obj_set_size(S.seg, 200, 50);
    lv_obj_set_pos(S.seg, 12, 8);
    lv_obj_set_style_bg_color(S.seg, CC_COL_SURFACE, 0);
    lv_obj_set_style_border_color(S.seg, CC_COL_BORDER, 0);
    lv_obj_set_style_pad_all(S.seg, 4, 0);
    lv_obj_set_style_bg_color(S.seg, CC_COL_SURFACE2, LV_PART_ITEMS);
    lv_obj_set_style_bg_color(S.seg, CC_COL_ACCENT, LV_PART_ITEMS | LV_STATE_CHECKED);
    lv_obj_set_style_text_color(S.seg, CC_COL_TEXT, LV_PART_ITEMS);
    lv_obj_add_event_cb(S.seg, mode_cb, LV_EVENT_VALUE_CHANGED, NULL);

    S.ta = lv_textarea_create(c);
    lv_textarea_set_one_line(S.ta, true);
    lv_textarea_set_placeholder_text(S.ta, CC_ICON_FILTER " ID (Hex)");
    lv_textarea_set_accepted_chars(S.ta, "0123456789ABCDEFabcdef");
    lv_textarea_set_max_length(S.ta, 8);
    lv_obj_set_size(S.ta, 170, 50);
    lv_obj_set_pos(S.ta, 222, 8);
    lv_obj_set_style_bg_color(S.ta, CC_COL_SURFACE, 0);
    lv_obj_set_style_border_color(S.ta, CC_COL_BORDER, 0);
    lv_obj_add_event_cb(S.ta, ta_focus_cb, LV_EVENT_FOCUSED, NULL);
    lv_obj_add_event_cb(S.ta, filter_changed_cb, LV_EVENT_VALUE_CHANGED, NULL);

    S.dd_type = lv_dropdown_create(c);
    lv_dropdown_set_options(S.dd_type, "Alle\nStandard\nExtended");
    lv_obj_set_size(S.dd_type, 150, 50);
    lv_obj_set_pos(S.dd_type, 402, 8);
    lv_obj_set_style_bg_color(S.dd_type, CC_COL_SURFACE, 0);
    lv_obj_set_style_border_color(S.dd_type, CC_COL_BORDER, 0);
    lv_obj_add_event_cb(S.dd_type, filter_changed_cb, LV_EVENT_VALUE_CHANGED, NULL);

    S.cb_hl = lv_checkbox_create(c);
    lv_checkbox_set_text(S.cb_hl, "Änderungen hervorheben");
    lv_obj_set_style_text_font(S.cb_hl, &cc_font_14, 0);
    lv_obj_add_state(S.cb_hl, LV_STATE_CHECKED);
    lv_obj_set_pos(S.cb_hl, 566, 20);

    /* --- Tabelle --- */
    S.table = lv_table_create(c);
    lv_obj_set_size(S.table, 562, 262);
    lv_obj_set_pos(S.table, 12, 66);
    lv_obj_set_style_bg_color(S.table, CC_COL_SURFACE, 0);
    lv_obj_set_style_border_color(S.table, CC_COL_BORDER, 0);
    lv_obj_set_style_radius(S.table, 10, 0);
    lv_obj_set_style_pad_all(S.table, 0, 0);
    lv_obj_set_style_text_font(S.table, &cc_font_14, LV_PART_ITEMS);
    lv_obj_set_style_bg_color(S.table, CC_COL_SURFACE, LV_PART_ITEMS);
    lv_obj_set_style_border_width(S.table, 1, LV_PART_ITEMS);
    lv_obj_set_style_border_color(S.table, lv_color_hex(0x242424), LV_PART_ITEMS);
    lv_obj_set_style_border_side(S.table, LV_BORDER_SIDE_BOTTOM, LV_PART_ITEMS);
    lv_obj_set_style_pad_ver(S.table, 5, LV_PART_ITEMS);
    lv_obj_set_style_pad_hor(S.table, 4, LV_PART_ITEMS);
    lv_obj_add_flag(S.table, LV_OBJ_FLAG_SEND_DRAW_TASK_EVENTS);
    lv_obj_add_event_cb(S.table, table_draw_cb, LV_EVENT_DRAW_TASK_ADDED, NULL);
    setup_columns();

    /* --- Seitenleiste --- */
    lv_obj_t *side = lv_obj_create(c);
    lv_obj_set_size(side, 202, 262);
    lv_obj_set_pos(side, 586, 66);
    lv_obj_set_style_bg_opa(side, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(side, 0, 0);
    lv_obj_set_style_pad_all(side, 0, 0);
    lv_obj_set_style_pad_row(side, 8, 0);
    lv_obj_set_flex_flow(side, LV_FLEX_FLOW_COLUMN);
    lv_obj_remove_flag(side, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *c1 = cc_card(side, lv_pct(100), 70);
    lv_obj_set_style_pad_all(c1, 8, 0);
    S.l_rec = cc_label(c1, &cc_font_14, CC_COL_TEXT, "");
    lv_label_set_recolor(S.l_rec, true);
    S.l_rec2 = cc_label(c1, &cc_font_14, CC_COL_TEXT2, "");
    lv_obj_align(S.l_rec2, LV_ALIGN_BOTTOM_LEFT, 0, 0);

    lv_obj_t *c2 = cc_card(side, lv_pct(100), 64);
    lv_obj_set_style_pad_all(c2, 8, 0);
    lv_obj_t *lt = cc_label(c2, &cc_font_14, CC_COL_TEXT2, CC_ICON_CHART "  Buslast*");
    (void)lt;
    S.l_load = cc_label(c2, &cc_font_18, CC_COL_TEXT, "0 %");
    lv_obj_align(S.l_load, LV_ALIGN_TOP_RIGHT, 0, -2);
    S.bar_load = lv_bar_create(c2);
    lv_obj_set_size(S.bar_load, lv_pct(100), 10);
    lv_obj_align(S.bar_load, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_color(S.bar_load, CC_COL_SURFACE2, 0);
    lv_obj_set_style_bg_color(S.bar_load, CC_COL_ACCENT, LV_PART_INDICATOR);

    lv_obj_t *c3 = cc_card(side, lv_pct(100), 116);
    lv_obj_set_style_pad_all(c3, 8, 0);
    lv_obj_set_style_pad_row(c3, 0, 0);
    lv_obj_set_flex_flow(c3, LV_FLEX_FLOW_COLUMN);
    S.l_msgs = stat_row(c3, CC_ICON_LIST, "Nachrichten");
    S.l_fps  = stat_row(c3, CC_ICON_HISTORY, "Frames/s");
    S.l_ids  = stat_row(c3, CC_ICON_SNIFFER, "IDs");
    S.l_lost = stat_row(c3, CC_ICON_ALERT, "Verloren");

    S.l_state = cc_label(c, &cc_font_14, CC_COL_TEXT2, "");
    lv_obj_set_pos(S.l_state, 14, 332);
    lv_obj_t *hint = cc_label(c, &cc_font_14, CC_COL_MUTED, "* Schätzung ohne Bitstuffing");
    lv_obj_set_pos(hint, 586, 332);

    /* --- Aktionsleiste --- */
    lv_obj_t *bar = lv_obj_create(c);
    lv_obj_set_size(bar, 776, 60);
    lv_obj_set_pos(bar, 12, 356);
    lv_obj_set_style_bg_opa(bar, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(bar, 0, 0);
    lv_obj_set_style_pad_all(bar, 0, 0);
    lv_obj_set_flex_flow(bar, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(bar, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_remove_flag(bar, LV_OBJ_FLAG_SCROLLABLE);
    S.btn_pause = cc_button(bar, S.paused ? CC_ICON_PLAY : CC_ICON_PAUSE, S.paused ? "Weiter" : "Pause", S.paused, pause_cb, NULL);
    S.btn_rec = cc_button(bar, CC_ICON_REC, "Aufnahme", false, rec_cb, NULL);
    lv_obj_t *bm = cc_button(bar, CC_ICON_MARKER, "Marker", false, marker_cb, NULL);
    lv_obj_t *br = cc_button(bar, CC_ICON_RESET, "Leeren", false, reset_cb, NULL);
    lv_obj_t *bl = cc_button(bar, CC_ICON_LAB, "Signal-Labor", false, lab_cb, NULL);
    lv_obj_set_width(S.btn_pause, 138);
    lv_obj_set_width(S.btn_rec, 160);
    lv_obj_set_width(bm, 130);
    lv_obj_set_width(br, 130);
    lv_obj_set_width(bl, 190);

    /* --- Hex-Tastatur für den ID-Filter --- */
    S.kb = lv_keyboard_create(c);
    lv_keyboard_set_map(S.kb, LV_KEYBOARD_MODE_USER_1, s_hex_map, s_hex_ctrl);
    lv_keyboard_set_mode(S.kb, LV_KEYBOARD_MODE_USER_1);
    lv_keyboard_set_textarea(S.kb, S.ta);
    lv_obj_set_size(S.kb, 800, 200);
    lv_obj_align(S.kb, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_color(S.kb, CC_COL_SURFACE, 0);
    lv_obj_set_style_bg_color(S.kb, CC_COL_SURFACE2, LV_PART_ITEMS);
    lv_obj_set_style_text_color(S.kb, CC_COL_TEXT, LV_PART_ITEMS);
    lv_obj_add_event_cb(S.kb, kb_event_cb, LV_EVENT_ALL, NULL);
    lv_obj_add_flag(S.kb, LV_OBJ_FLAG_HIDDEN);

    update_table();
    update_side();
    S.timer = lv_timer_create(timer_cb, REFRESH_MS, NULL);
}

void page_sniffer_destroy(void)
{
    if (S.timer) lv_timer_delete(S.timer);
    S.timer = NULL;
    lv_free(S.ent);
    lv_free(S.frames);
    S.ent = NULL;
    S.frames = NULL;
}
