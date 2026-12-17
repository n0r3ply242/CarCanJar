/* Einstellungen – Fahrzeugprofil, CAN, Display, Speicher, System */
#include "cc_ui_priv.h"
#include "cc_version.h"
#include <stdio.h>
#include <inttypes.h>

static const uint32_t s_bitrates[] = { 100000, 125000, 250000, 500000, 800000, 1000000 };
#define N_BITRATES (sizeof(s_bitrates) / sizeof(s_bitrates[0]))

static struct {
    lv_obj_t *l_sys, *l_sd;
    lv_timer_t *timer;
} T;

static lv_obj_t *setting_row(lv_obj_t *parent, const char *icon, const char *name, const char *note)
{
    lv_obj_t *r = lv_obj_create(parent);
    lv_obj_set_size(r, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_style_min_height(r, 68, 0);
    lv_obj_set_style_bg_color(r, CC_COL_SURFACE, 0);
    lv_obj_set_style_border_color(r, CC_COL_BORDER, 0);
    lv_obj_set_style_radius(r, 10, 0);
    lv_obj_set_style_pad_all(r, 10, 0);
    lv_obj_remove_flag(r, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *ic = cc_label(r, &cc_font_24, CC_COL_ACCENT, icon);
    lv_obj_align(ic, LV_ALIGN_LEFT_MID, 0, 0);
    lv_obj_t *n = cc_label(r, &cc_font_18, CC_COL_TEXT, name);
    lv_obj_align(n, LV_ALIGN_TOP_LEFT, 44, note ? 0 : 12);
    if (note) {
        lv_obj_t *t = cc_label(r, &cc_font_14, CC_COL_TEXT2, note);
        lv_obj_set_width(t, 330);
        lv_label_set_long_mode(t, LV_LABEL_LONG_MODE_WRAP);
        lv_obj_align(t, LV_ALIGN_TOP_LEFT, 44, 26);
    }
    return r;
}

static void vehicle_cb(lv_event_t *e) { (void)e; cc_ui_show(CC_PAGE_VEHICLE); }

static void bitrate_cb(lv_event_t *e)
{
    uint32_t sel = lv_dropdown_get_selected(lv_event_get_target_obj(e));
    if (sel < N_BITRATES) {
        g_cc.settings.can_bitrate = s_bitrates[sel];
        cc_hal_settings_save(&g_cc.settings);
        cc_hal_can_start(g_cc.settings.can_bitrate);
    }
}

static void bl_cb(lv_event_t *e)
{
    g_cc.settings.backlight_on = lv_obj_has_state(lv_event_get_target_obj(e), LV_STATE_CHECKED);
    cc_hal_settings_save(&g_cc.settings);
    cc_hal_backlight_set(g_cc.settings.backlight_on);
}

static void usb_cb(lv_event_t *e)
{
    g_cc.settings.usb_can_stream = lv_obj_has_state(lv_event_get_target_obj(e), LV_STATE_CHECKED);
    cc_hal_settings_save(&g_cc.settings);
}

static void dbg_cb(lv_event_t *e)
{
    g_cc.settings.debug_log = lv_obj_has_state(lv_event_get_target_obj(e), LV_STATE_CHECKED);
    cc_hal_settings_save(&g_cc.settings);
}

static void sd_cb(lv_event_t *e) { (void)e; cc_hal_sd_remount(); }

static lv_obj_t *add_switch(lv_obj_t *row, bool on, lv_event_cb_t cb)
{
    lv_obj_t *sw = lv_switch_create(row);
    lv_obj_set_size(sw, 70, 38);
    lv_obj_align(sw, LV_ALIGN_RIGHT_MID, 0, 0);
    lv_obj_set_style_bg_color(sw, CC_COL_SURFACE2, 0);
    lv_obj_set_style_bg_color(sw, CC_COL_ACCENT, LV_PART_INDICATOR | LV_STATE_CHECKED);
    if (on) lv_obj_add_state(sw, LV_STATE_CHECKED);
    lv_obj_add_event_cb(sw, cb, LV_EVENT_VALUE_CHANGED, NULL);
    return sw;
}

static void update(lv_timer_t *t)
{
    (void)t;
    cc_sysinfo_t si;
    cc_hal_get_sysinfo(&si);
    char ps[24], pf[24], fl[24], hf[24];
    cc_format_bytes(ps, sizeof(ps), si.psram_total);
    cc_format_bytes(pf, sizeof(pf), si.psram_free);
    cc_format_bytes(fl, sizeof(fl), si.flash_bytes);
    cc_format_bytes(hf, sizeof(hf), si.heap_free);
    lv_label_set_text_fmt(T.l_sys,
        "Firmware: " CC_FW_NAME " v" CC_FW_VERSION "\n"
        "Hardware: " CC_HW_CODENAME " \xE2\x80\xA2 %s\n"
        "Chip: %s \xE2\x80\xA2 %lu MHz\n"
        "Flash: %s \xE2\x80\xA2 PSRAM: %s (frei %s)\n"
        "Heap frei: %s \xE2\x80\xA2 Laufzeit: %lu s\n"
        "ESP-IDF: %s \xE2\x80\xA2 LVGL: %s",
        si.platform, si.chip, (unsigned long)si.cpu_mhz, fl, ps, pf, hf,
        (unsigned long)si.uptime_s, si.idf_version, si.lvgl_version);

    cc_sd_info_t sd;
    cc_hal_sd_get_info(&sd);
    if (sd.mounted) {
        char a[24], b[24];
        cc_format_bytes(a, sizeof(a), sd.free_bytes);
        cc_format_bytes(b, sizeof(b), sd.total_bytes);
        lv_label_set_text_fmt(T.l_sd, "Eingebunden (%s) \xE2\x80\xA2 frei %s von %s", sd.card_name, a, b);
    } else {
        lv_label_set_text(T.l_sd, "Nicht eingebunden \xE2\x80\xA2 keine automatische Formatierung");
    }
}

void page_settings_create(lv_obj_t *c)
{
    lv_obj_t *col = cc_scroll_col(c);
    lv_obj_t *r;

    r = setting_row(col, CC_ICON_CAR, "Fahrzeugprofil", g_cc.vehicle ? g_cc.vehicle->title : "nicht gewählt");
    lv_obj_t *b = cc_button(r, CC_ICON_RIGHT, "Ändern", false, vehicle_cb, NULL);
    lv_obj_set_width(b, 160);
    lv_obj_align(b, LV_ALIGN_RIGHT_MID, 0, 0);

    r = setting_row(col, CC_ICON_SNIFFER, "CAN-Bitrate", "Immer Listen-only (kein Senden, kein ACK). Startwert laut Profil, am Fahrzeug prüfen.");
    lv_obj_t *dd = lv_dropdown_create(r);
    lv_dropdown_set_options(dd, "100 kbit/s\n125 kbit/s\n250 kbit/s\n500 kbit/s\n800 kbit/s\n1000 kbit/s");
    for (uint32_t i = 0; i < N_BITRATES; i++) {
        if (s_bitrates[i] == g_cc.settings.can_bitrate) lv_dropdown_set_selected(dd, i);
    }
    lv_obj_set_size(dd, 190, 48);
    lv_obj_align(dd, LV_ALIGN_RIGHT_MID, 0, 0);
    lv_obj_add_event_cb(dd, bitrate_cb, LV_EVENT_VALUE_CHANGED, NULL);

    r = setting_row(col, CC_ICON_SUN, "Display-Beleuchtung",
                    "Laut Waveshare nur Ein/Aus über CH422G EXIO2 – Helligkeitsregelung nicht dokumentiert.");
    add_switch(r, g_cc.settings.backlight_on, bl_cb);

    r = setting_row(col, CC_ICON_SD, "SD-Karte", "");
    T.l_sd = lv_obj_get_child(r, 2);
    b = cc_button(r, CC_ICON_RESET, "Neu einbinden", false, sd_cb, NULL);
    lv_obj_set_width(b, 200);
    lv_obj_align(b, LV_ALIGN_RIGHT_MID, 0, 0);

    r = setting_row(col, CC_ICON_USB, "USB: CAN-Frames ausgeben", "Textausgabe empfangener Frames auf der USB-Konsole (USB-Serial-JTAG).");
    add_switch(r, g_cc.settings.usb_can_stream, usb_cb);

    r = setting_row(col, CC_ICON_BUG, "Debug-Ausgaben", "Ausführliche Protokollausgabe auf USB.");
    add_switch(r, g_cc.settings.debug_log, dbg_cb);

    cc_feature_row(col, CC_ICON_WIFI, "WLAN", CC_FEAT_PLANNED, "Datenübertragung und Updates – folgt in einer späteren Version.");
    cc_feature_row(col, CC_ICON_CALENDAR, "Datum und Uhrzeit", CC_FEAT_PLANNED, "RTC PCF85063A auf der Platine – Treiber folgt in V0.2.");

    r = setting_row(col, CC_ICON_MEMORY, "System- und Speicherinformationen", NULL);
    T.l_sys = cc_label(r, &cc_font_14, CC_COL_TEXT2, "");
    lv_obj_align(T.l_sys, LV_ALIGN_TOP_LEFT, 44, 30);

    update(NULL);
    T.timer = lv_timer_create(update, 1000, NULL);
}

void page_settings_destroy(void)
{
    if (T.timer) lv_timer_delete(T.timer);
    T.timer = NULL;
}
