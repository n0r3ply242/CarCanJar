/* Fahrzeugauswahl und Hauptmenü (3x3) – Gestaltung nach Designreferenz */
#include "cc_ui_priv.h"

/* ---------------- Fahrzeugauswahl ---------------- */
static void vehicle_click(lv_event_t *e)
{
    cc_ui_select_vehicle((int)(intptr_t)lv_event_get_user_data(e));
}

void page_vehicle_create(lv_obj_t *c)
{
    for (int i = 0; i < CC_VEHICLE_COUNT; i++) {
        const cc_vehicle_profile_t *v = cc_vehicle_get((cc_vehicle_id_t)i);
        lv_obj_t *card = lv_button_create(c);
        lv_obj_set_size(card, 244, 292);
        lv_obj_set_pos(card, 16 + i * 260, 16);
        lv_obj_set_style_bg_color(card, CC_COL_SURFACE, 0);
        lv_obj_set_style_bg_color(card, CC_COL_SURFACE2, LV_STATE_PRESSED);
        lv_obj_set_style_radius(card, 14, 0);
        lv_obj_set_style_shadow_width(card, 0, 0);
        lv_obj_set_style_border_width(card, 2, 0);
        bool sel = g_cc.settings.vehicle == i;
        lv_obj_set_style_border_color(card, sel ? CC_COL_ACCENT : CC_COL_BORDER, 0);
        lv_obj_set_style_border_side(card, LV_BORDER_SIDE_FULL, 0);

        lv_obj_t *bar = lv_obj_create(card);
        lv_obj_set_size(bar, lv_pct(100), 5);
        lv_obj_align(bar, LV_ALIGN_BOTTOM_MID, 0, 6);
        lv_obj_set_style_bg_color(bar, CC_COL_ACCENT, 0);
        lv_obj_set_style_border_width(bar, 0, 0);
        lv_obj_set_style_radius(bar, 2, 0);

        lv_obj_t *ic = cc_label(card, &cc_icons_44, sel ? CC_COL_ACCENT : CC_COL_TEXT, v->icon);
        lv_obj_set_style_transform_scale(ic, 512, 0);   /* 2x -> ca. 88 px */
        lv_obj_set_style_transform_pivot_x(ic, lv_pct(50), 0);
        lv_obj_set_style_transform_pivot_y(ic, lv_pct(50), 0);
        lv_obj_align(ic, LV_ALIGN_TOP_MID, 0, 50);

        lv_obj_t *t = cc_label(card, &cc_font_24, CC_COL_TEXT, v->title);
        lv_obj_align(t, LV_ALIGN_TOP_MID, 0, 160);
        lv_obj_t *s = cc_label(card, &cc_font_14, CC_COL_TEXT2, v->subtitle);
        lv_obj_set_width(s, 220);
        lv_obj_set_style_text_align(s, LV_TEXT_ALIGN_CENTER, 0);
        lv_label_set_long_mode(s, LV_LABEL_LONG_MODE_WRAP);
        lv_obj_align(s, LV_ALIGN_TOP_MID, 0, 196);
        if (sel) {
            lv_obj_t *a = cc_label(card, &cc_font_14, CC_COL_ACCENT, CC_ICON_OK "  Aktiv");
            lv_obj_align(a, LV_ALIGN_TOP_MID, 0, 240);
        }
        lv_obj_add_event_cb(card, vehicle_click, LV_EVENT_CLICKED, (void *)(intptr_t)i);
    }
    lv_obj_t *n = cc_notice(c, CC_ICON_INFO,
        "Das Profil legt Startbitrate, bekannte Signale und Diagnosemöglichkeiten fest. "
        "Fahrzeugspezifische Signale sind erst nach Verifikation hinterlegt. W251: aktive Anfragen nur nach Bestätigung.",
        false);
    lv_obj_set_width(n, 768);
    lv_obj_set_pos(n, 16, 330);
}

/* ---------------- Hauptmenü ---------------- */
typedef struct {
    const char *icon;
    const char *name;
    cc_page_t page;
} tile_t;

static const tile_t s_tiles[9] = {
    { CC_ICON_DASHBOARD, "Dashboard",     CC_PAGE_DASHBOARD },
    { CC_ICON_DTC,       "Fehlersuche",   CC_PAGE_DTC },
    { CC_ICON_ECU,       "Steuergeräte",  CC_PAGE_ECU },
    { CC_ICON_CONTROL,   "Steuerung",     CC_PAGE_CONTROL },
    { CC_ICON_SNIFFER,   "CAN-Sniffer",   CC_PAGE_SNIFFER },
    { CC_ICON_LOGGER,    "Datenlogger",   CC_PAGE_LOGGER },
    { CC_ICON_AI,        "KI-Diagnose",   CC_PAGE_AI },
    { CC_ICON_SERVICE,   "Service",       CC_PAGE_SERVICE },
    { CC_ICON_SETTINGS,  "Einstellungen", CC_PAGE_SETTINGS },
};

static void tile_click(lv_event_t *e)
{
    cc_ui_show((cc_page_t)(intptr_t)lv_event_get_user_data(e));
}

void page_menu_create(lv_obj_t *c)
{
    const int w = 252, h = 120, gx = 12, gy = 12, x0 = 10, y0 = 14;
    for (int i = 0; i < 9; i++) {
        const tile_t *t = &s_tiles[i];
        lv_obj_t *b = lv_button_create(c);
        lv_obj_set_size(b, w, h);
        lv_obj_set_pos(b, x0 + (i % 3) * (w + gx), y0 + (i / 3) * (h + gy));
        lv_obj_set_style_bg_color(b, CC_COL_SURFACE, 0);
        lv_obj_set_style_bg_color(b, CC_COL_SURFACE2, LV_STATE_PRESSED);
        lv_obj_set_style_border_color(b, CC_COL_BORDER, 0);
        lv_obj_set_style_border_color(b, CC_COL_ACCENT, LV_STATE_PRESSED);
        lv_obj_set_style_border_width(b, 1, 0);
        lv_obj_set_style_radius(b, 12, 0);
        lv_obj_set_style_shadow_width(b, 0, 0);
        lv_obj_set_style_pad_all(b, 0, 0);

        /* roter Akzentstreifen unten rechts wie in der Designreferenz */
        lv_obj_t *bar = lv_obj_create(b);
        lv_obj_set_size(bar, w / 2, 5);
        lv_obj_align(bar, LV_ALIGN_BOTTOM_RIGHT, 0, 0);
        lv_obj_set_style_bg_color(bar, CC_COL_ACCENT, 0);
        lv_obj_set_style_border_width(bar, 0, 0);
        lv_obj_set_style_radius(bar, 0, 0);

        lv_obj_t *ic = cc_label(b, &cc_icons_44, i % 2 ? CC_COL_ACCENT : CC_COL_TEXT, t->icon);
        lv_obj_align(ic, LV_ALIGN_LEFT_MID, 14, -2);
        lv_obj_t *l = cc_label(b, &cc_font_24, CC_COL_TEXT, t->name);
        lv_obj_align(l, LV_ALIGN_LEFT_MID, 72, -2);
        lv_obj_add_event_cb(b, tile_click, LV_EVENT_CLICKED, (void *)(intptr_t)t->page);
    }
}
