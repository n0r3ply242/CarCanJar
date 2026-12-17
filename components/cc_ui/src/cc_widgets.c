#include "cc_ui_priv.h"
#include <stdio.h>
#include <inttypes.h>
#include <string.h>

lv_obj_t *cc_card(lv_obj_t *parent, int32_t w, int32_t h)
{
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_set_size(o, w, h);
    lv_obj_set_style_bg_color(o, CC_COL_SURFACE, 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(o, CC_COL_BORDER, 0);
    lv_obj_set_style_border_width(o, 1, 0);
    lv_obj_set_style_radius(o, 10, 0);
    lv_obj_set_style_pad_all(o, 12, 0);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    return o;
}

lv_obj_t *cc_label(lv_obj_t *parent, const lv_font_t *font, lv_color_t col, const char *txt)
{
    lv_obj_t *l = lv_label_create(parent);
    lv_obj_set_style_text_font(l, font, 0);
    lv_obj_set_style_text_color(l, col, 0);
    lv_label_set_text(l, txt ? txt : "");
    return l;
}

static void style_button(lv_obj_t *b, bool accent)
{
    lv_obj_set_style_bg_color(b, accent ? CC_COL_ACCENT : CC_COL_SURFACE2, 0);
    lv_obj_set_style_bg_color(b, accent ? CC_COL_ACCENT_DK : CC_COL_BORDER, LV_STATE_PRESSED);
    lv_obj_set_style_border_color(b, accent ? CC_COL_ACCENT : CC_COL_BORDER, 0);
}

lv_obj_t *cc_button(lv_obj_t *parent, const char *icon, const char *text, bool accent,
                    lv_event_cb_t cb, void *user)
{
    lv_obj_t *b = lv_button_create(parent);
    lv_obj_set_height(b, 56);
    lv_obj_set_style_radius(b, 10, 0);
    lv_obj_set_style_border_width(b, 1, 0);
    lv_obj_set_style_shadow_width(b, 0, 0);
    lv_obj_set_style_pad_hor(b, 14, 0);
    style_button(b, accent);
    lv_obj_t *l = lv_label_create(b);
    lv_obj_set_style_text_font(l, &cc_font_18, 0);
    lv_obj_set_style_text_color(l, CC_COL_TEXT, 0);
    lv_obj_center(l);
    if (icon && text) {
        lv_label_set_text_fmt(l, "%s  %s", icon, text);
    } else {
        lv_label_set_text(l, icon ? icon : text);
    }
    if (cb) {
        lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, user);
    }
    return b;
}

void cc_button_set(lv_obj_t *btn, const char *icon, const char *text, bool accent)
{
    lv_obj_t *l = lv_obj_get_child(btn, 0);
    if (icon && text) {
        lv_label_set_text_fmt(l, "%s  %s", icon, text);
    } else {
        lv_label_set_text(l, icon ? icon : text);
    }
    style_button(btn, accent);
}

lv_obj_t *cc_feature_row(lv_obj_t *parent, const char *icon, const char *name, cc_feat_t st, const char *note)
{
    lv_obj_t *row = lv_obj_create(parent);
    lv_obj_set_size(row, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_style_min_height(row, 52, 0);
    lv_obj_set_style_bg_color(row, CC_COL_SURFACE, 0);
    lv_obj_set_style_border_width(row, 1, 0);
    lv_obj_set_style_border_color(row, CC_COL_BORDER, 0);
    lv_obj_set_style_radius(row, 8, 0);
    lv_obj_set_style_pad_all(row, 10, 0);
    lv_obj_set_style_pad_column(row, 10, 0);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_remove_flag(row, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *ic = cc_label(row, &cc_font_24, CC_COL_ACCENT, icon);
    lv_obj_set_width(ic, 30);

    lv_obj_t *txt = lv_obj_create(row);
    lv_obj_set_height(txt, LV_SIZE_CONTENT);
    lv_obj_set_flex_grow(txt, 1);
    lv_obj_set_style_bg_opa(txt, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(txt, 0, 0);
    lv_obj_set_style_pad_all(txt, 0, 0);
    lv_obj_set_style_pad_row(txt, 2, 0);
    lv_obj_set_flex_flow(txt, LV_FLEX_FLOW_COLUMN);
    lv_obj_remove_flag(txt, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *nm = cc_label(txt, &cc_font_18, CC_COL_TEXT, name);
    lv_obj_set_width(nm, lv_pct(100));
    lv_label_set_long_mode(nm, LV_LABEL_LONG_MODE_WRAP);
    if (note) {
        lv_obj_t *nt = cc_label(txt, &cc_font_14, CC_COL_TEXT2, note);
        lv_obj_set_width(nt, lv_pct(100));
        lv_label_set_long_mode(nt, LV_LABEL_LONG_MODE_WRAP);
    }
    static const char *chip_txt[] = { "Verfügbar", "Geplant", "Deaktiviert" };
    lv_obj_t *chip = lv_label_create(row);
    lv_label_set_text(chip, chip_txt[st]);
    lv_obj_set_style_text_font(chip, &cc_font_14, 0);
    lv_obj_set_style_pad_hor(chip, 10, 0);
    lv_obj_set_style_pad_ver(chip, 4, 0);
    lv_obj_set_style_radius(chip, 12, 0);
    lv_obj_set_style_bg_opa(chip, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(chip, 1, 0);
    if (st == CC_FEAT_OK) {
        lv_obj_set_style_bg_color(chip, lv_color_hex(0x0F2A17), 0);
        lv_obj_set_style_border_color(chip, CC_COL_OK, 0);
        lv_obj_set_style_text_color(chip, CC_COL_OK, 0);
    } else if (st == CC_FEAT_PLANNED) {
        lv_obj_set_style_bg_color(chip, CC_COL_SURFACE2, 0);
        lv_obj_set_style_border_color(chip, CC_COL_MUTED, 0);
        lv_obj_set_style_text_color(chip, CC_COL_TEXT2, 0);
    } else {
        lv_obj_set_style_bg_color(chip, lv_color_hex(0x2A0E0E), 0);
        lv_obj_set_style_border_color(chip, CC_COL_ACCENT, 0);
        lv_obj_set_style_text_color(chip, CC_COL_ACCENT, 0);
    }
    return row;
}

lv_obj_t *cc_notice(lv_obj_t *parent, const char *icon, const char *text, bool accent)
{
    lv_obj_t *n = lv_obj_create(parent);
    lv_obj_set_size(n, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_style_bg_color(n, accent ? lv_color_hex(0x2A0E0E) : CC_COL_SURFACE, 0);
    lv_obj_set_style_border_color(n, accent ? CC_COL_ACCENT : CC_COL_BORDER, 0);
    lv_obj_set_style_border_width(n, 1, 0);
    lv_obj_set_style_radius(n, 8, 0);
    lv_obj_set_style_pad_all(n, 10, 0);
    lv_obj_remove_flag(n, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *l = lv_label_create(n);
    lv_obj_set_width(l, lv_pct(100));
    lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_WRAP);
    lv_obj_set_style_text_font(l, &cc_font_14, 0);
    lv_obj_set_style_text_color(l, CC_COL_TEXT, 0);
    lv_label_set_text_fmt(l, "%s  %s", icon ? icon : CC_ICON_INFO, text);
    return n;
}

lv_obj_t *cc_scroll_col(lv_obj_t *parent)
{
    lv_obj_t *c = lv_obj_create(parent);
    lv_obj_set_size(c, lv_pct(100), lv_pct(100));
    lv_obj_set_style_bg_opa(c, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(c, 0, 0);
    lv_obj_set_style_pad_all(c, 12, 0);
    lv_obj_set_style_pad_row(c, 8, 0);
    lv_obj_set_flex_flow(c, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_scroll_dir(c, LV_DIR_VER);
    return c;
}

void cc_format_bytes(char *buf, size_t len, uint64_t b)
{
    if (b >= 1024ull * 1024 * 1024) {
        snprintf(buf, len, "%.1f GB", (double)b / (1024.0 * 1024 * 1024));
    } else if (b >= 1024ull * 1024) {
        snprintf(buf, len, "%.1f MB", (double)b / (1024.0 * 1024));
    } else if (b >= 1024) {
        snprintf(buf, len, "%.1f kB", (double)b / 1024.0);
    } else {
        snprintf(buf, len, "%" PRIu64 " B", b);
    }
    for (char *p = buf; *p; p++) {
        if (*p == '.') *p = ',';   /* deutsches Dezimalkomma */
    }
}

void cc_format_thousands(char *buf, size_t len, uint64_t v)
{
    char tmp[32];
    snprintf(tmp, sizeof(tmp), "%" PRIu64, v);
    size_t n = strlen(tmp), o = 0;
    for (size_t i = 0; i < n && o + 1 < len; i++) {
        buf[o++] = tmp[i];
        size_t rest = n - i - 1;
        if (rest && rest % 3 == 0 && o + 1 < len) {
            buf[o++] = '.';
        }
    }
    buf[o] = '\0';
}
