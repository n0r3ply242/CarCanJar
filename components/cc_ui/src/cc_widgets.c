#include "cc_ui_priv.h"
#include <stdio.h>
#include <inttypes.h>
#include <string.h>

lv_obj_t *cc_card(lv_obj_t *parent, int32_t w, int32_t h)
{
    lv_obj_t *o = lv_obj_create(parent);
    (void)w; (void)h;
    lv_obj_set_size(o, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(o, LV_FLEX_FLOW_COLUMN);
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
    lv_obj_set_width(l, lv_pct(100));
    lv_label_set_long_mode(l,LV_LABEL_LONG_MODE_WRAP);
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
    lv_obj_set_size(b,lv_pct(100),LV_SIZE_CONTENT);
    lv_obj_set_style_min_height(b,72,0);
    lv_obj_set_style_pad_ver(b,16,0);
    lv_obj_set_flex_flow(b,LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_radius(b, 10, 0);
    lv_obj_set_style_border_width(b, 1, 0);
    lv_obj_set_style_shadow_width(b, 0, 0);
    lv_obj_set_style_pad_hor(b, 14, 0);
    style_button(b, accent);
    lv_obj_t *l = lv_label_create(b);
    lv_obj_set_style_text_font(l, &cc_body, 0);
    lv_obj_set_style_text_color(l, CC_COL_TEXT, 0);
    lv_obj_set_width(l,lv_pct(100));
    lv_obj_set_style_text_align(l,LV_TEXT_ALIGN_CENTER,0);
    lv_label_set_long_mode(l,LV_LABEL_LONG_MODE_WRAP);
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
    lv_obj_t *row=cc_card(parent,0,0);
    (void)icon;
    cc_label(row,&cc_body,CC_COL_TEXT,name);
    const char *status=st==CC_FEAT_OK?"Verfügbar":st==CC_FEAT_DISABLED?"Nicht verfügbar":"Nicht verifiziert";
    cc_label(row,&cc_font_24,st==CC_FEAT_OK?CC_COL_OK:CC_COL_WARN,status);
    if (note) cc_label(row,&cc_font_24,CC_COL_TEXT2,note);
    return row;
}

lv_obj_t *cc_notice(lv_obj_t *parent,const char *icon,const char *text,bool accent)
{
    (void)icon;
    lv_obj_t *row=cc_card(parent,0,0);
    cc_label(row,&cc_font_24,accent?CC_COL_WARN:CC_COL_TEXT,text);
    return row;
}

lv_obj_t *cc_scroll_col(lv_obj_t *parent)
{
    lv_obj_t *col=cc_card(parent,0,0);
    lv_obj_set_style_pad_all(col,0,0);
    lv_obj_set_style_border_width(col,0,0);
    lv_obj_set_style_pad_row(col,14,0);
    return col;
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
