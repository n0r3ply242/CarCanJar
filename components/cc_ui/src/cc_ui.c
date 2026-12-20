/*
 * CarCanJar UI – Grundgerüst: Theme, Kopfzeile, Navigation.
 * Layout: Kopfzeile 64 px + Inhaltsbereich 416 px, 800x480 Querformat.
 */
#include "cc_ui_priv.h"
#include <stdio.h>
#ifdef ESP_PLATFORM
#include "diagnosis.h"
void scan_destroy(void);
#else
#define scan_destroy NULL
#endif

cc_ui_state_t g_cc;

static lv_obj_t *s_content;
static lv_obj_t *s_hdr_title, *s_hdr_sub, *s_hdr_icon, *s_hdr_back;
static lv_obj_t *s_hdr_can, *s_hdr_can_dot, *s_hdr_sd, *s_hdr_clock, *s_hdr_sim;
static cc_page_t s_page = CC_PAGE_COUNT;

static const cc_page_desc_t s_pages[CC_PAGE_COUNT] = {
    [CC_PAGE_VEHICLE]   = { "Fahrzeug auswählen", "Profil für Diagnose und CAN", CC_ICON_CAR, CC_PAGE_MENU, page_vehicle_create, NULL },
    [CC_PAGE_MENU]      = { NULL, NULL, NULL, CC_PAGE_VEHICLE, page_menu_create, NULL },
    [CC_PAGE_DASHBOARD] = { "Dashboard", "Live-Fahrzeugdaten", CC_ICON_DASHBOARD, CC_PAGE_MENU, page_dashboard_create, NULL },
    [CC_PAGE_DTC]       = { "Fehlersuche", "Fehlerspeicher, Details und Diagnose", CC_ICON_DTC, CC_PAGE_MENU, page_dtc_create, scan_destroy },
    [CC_PAGE_ECU]       = { "Steuergeräte", "Erkennung und Identifikation", CC_ICON_ECU, CC_PAGE_MENU, page_ecu_create, NULL },
    [CC_PAGE_CONTROL]   = { "Steuerung", "Stellgliedtests (gesperrt)", CC_ICON_CONTROL, CC_PAGE_MENU, page_control_create, NULL },
    [CC_PAGE_SNIFFER]   = { "CAN-Sniffer", "Passiver CAN-Live-Mitschnitt", CC_ICON_SNIFFER, CC_PAGE_MENU, page_sniffer_create, page_sniffer_destroy },
    [CC_PAGE_LOGGER]    = { "Datenlogger", "Aufzeichnungen auf microSD", CC_ICON_LOGGER, CC_PAGE_MENU, page_logger_create, page_logger_destroy },
    [CC_PAGE_AI]        = { "KI-Diagnose", "Schnittstelle vorbereitet", CC_ICON_AI, CC_PAGE_MENU, page_ai_create, NULL },
    [CC_PAGE_SERVICE]   = { "Service", "Wartung und Reparatur", CC_ICON_SERVICE, CC_PAGE_MENU, page_service_create, NULL },
    [CC_PAGE_SETTINGS]  = { "Einstellungen", "System und Fahrzeugprofil", CC_ICON_SETTINGS, CC_PAGE_MENU, page_settings_create, page_settings_destroy },
#ifdef ESP_PLATFORM
    [CC_PAGE_WIFI] = { "WLAN", "2,4 GHz", CC_ICON_WIFI, CC_PAGE_SETTINGS, page_wifi, NULL },
    [CC_PAGE_FIN] = { "Fahrzeugordner", "FIN / VIN", CC_ICON_CAR, CC_PAGE_LOGGER, page_fin, NULL },
    [CC_PAGE_FILES] = { "SD-Dateien", "Nur lesen", CC_ICON_SD, CC_PAGE_LOGGER, page_files, NULL },
#endif
    [CC_PAGE_LAB]       = { "Signal-Labor", "CAN-Sniffer \xE2\x80\xBA Ereignisanalyse", CC_ICON_LAB, CC_PAGE_SNIFFER, page_lab_create, NULL },
};

static void back_cb(lv_event_t *e)
{
    (void)e;
    if (s_page < CC_PAGE_COUNT) {
        cc_ui_show(s_pages[s_page].parent);
    }
}

static void build_header(lv_obj_t *scr)
{
    lv_obj_t *h = lv_obj_create(scr);
    lv_obj_set_size(h, 800, CC_HEADER_H);
    lv_obj_set_pos(h, 0, 0);
    lv_obj_set_style_bg_color(h, CC_COL_BG, 0);
    lv_obj_set_style_radius(h, 0, 0);
    lv_obj_set_style_border_side(h, LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_set_style_border_color(h, CC_COL_ACCENT, 0);
    lv_obj_set_style_border_width(h, 2, 0);
    lv_obj_set_style_pad_all(h, 0, 0);
    lv_obj_remove_flag(h, LV_OBJ_FLAG_SCROLLABLE);

    /* Zurück-Taste (auf Unterseiten), sonst Logo */
    s_hdr_back = lv_button_create(h);
    lv_obj_set_size(s_hdr_back, 94, 52);
    lv_obj_align(s_hdr_back, LV_ALIGN_LEFT_MID, 6, 0);
    lv_obj_set_style_bg_color(s_hdr_back, CC_COL_SURFACE2, 0);
    lv_obj_set_style_bg_color(s_hdr_back, CC_COL_ACCENT_DK, LV_STATE_PRESSED);
    lv_obj_set_style_radius(s_hdr_back, 10, 0);
    lv_obj_set_style_shadow_width(s_hdr_back, 0, 0);
    lv_obj_t *bl = cc_label(s_hdr_back, &cc_font_18, CC_COL_TEXT, "Zurück");
    lv_obj_center(bl);
    lv_obj_add_event_cb(s_hdr_back, back_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *logo = lv_label_create(h);
    lv_label_set_recolor(logo, true);
    lv_obj_set_style_text_font(logo, &cc_font_18, 0);
    lv_obj_set_style_text_color(logo, CC_COL_TEXT, 0);
    lv_label_set_text(logo, "CarCan#DC2626 Jar#");
    lv_obj_align(logo, LV_ALIGN_LEFT_MID, 108, 0);

    s_hdr_icon = cc_label(h, &cc_font_24, CC_COL_ACCENT, "");
    lv_obj_align(s_hdr_icon, LV_ALIGN_LEFT_MID, 222, 0);
    s_hdr_title = cc_label(h, &cc_font_24, CC_COL_TEXT, "");
    lv_obj_set_width(s_hdr_title, 215);
    lv_label_set_long_mode(s_hdr_title, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_align(s_hdr_title, LV_ALIGN_TOP_LEFT, 262, 6);
    s_hdr_sub = cc_label(h, &cc_font_14, CC_COL_TEXT2, "");
    lv_obj_set_width(s_hdr_sub, 215);
    lv_label_set_long_mode(s_hdr_sub, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_align(s_hdr_sub, LV_ALIGN_TOP_LEFT, 262, 38);

    /* rechts: SIM-Kennzeichnung, CAN-Status, SD, Uhr */
    s_hdr_clock = cc_label(h, &cc_font_18, CC_COL_TEXT, "--:--");
    lv_obj_align(s_hdr_clock, LV_ALIGN_RIGHT_MID, -12, 0);
    s_hdr_sd = cc_label(h, &cc_font_24, CC_COL_MUTED, CC_ICON_SD);
    lv_obj_align(s_hdr_sd, LV_ALIGN_RIGHT_MID, -82, 0);

    s_hdr_can = lv_obj_create(h);
    lv_obj_set_size(s_hdr_can, LV_SIZE_CONTENT, 34);
    lv_obj_set_style_bg_color(s_hdr_can, CC_COL_SURFACE, 0);
    lv_obj_set_style_border_color(s_hdr_can, CC_COL_BORDER, 0);
    lv_obj_set_style_border_width(s_hdr_can, 1, 0);
    lv_obj_set_style_radius(s_hdr_can, 8, 0);
    lv_obj_set_style_pad_hor(s_hdr_can, 10, 0);
    lv_obj_set_style_pad_ver(s_hdr_can, 0, 0);
    lv_obj_set_flex_flow(s_hdr_can, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(s_hdr_can, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(s_hdr_can, 6, 0);
    lv_obj_remove_flag(s_hdr_can, LV_OBJ_FLAG_SCROLLABLE);
    s_hdr_can_dot = lv_obj_create(s_hdr_can);
    lv_obj_set_size(s_hdr_can_dot, 10, 10);
    lv_obj_set_style_radius(s_hdr_can_dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(s_hdr_can_dot, 0, 0);
    lv_obj_t *cl = cc_label(s_hdr_can, &cc_font_14, CC_COL_TEXT, "CAN");
    lv_label_set_recolor(cl, true);
    lv_obj_align(s_hdr_can, LV_ALIGN_RIGHT_MID, -118, 0);

    s_hdr_sim = lv_label_create(h);
    lv_label_set_text(s_hdr_sim, "SIM");
    lv_obj_set_style_text_font(s_hdr_sim, &cc_font_14, 0);
    lv_obj_set_style_text_color(s_hdr_sim, CC_COL_ACCENT, 0);
    lv_obj_set_style_border_color(s_hdr_sim, CC_COL_ACCENT, 0);
    lv_obj_set_style_border_width(s_hdr_sim, 1, 0);
    lv_obj_set_style_radius(s_hdr_sim, 6, 0);
    lv_obj_set_style_pad_hor(s_hdr_sim, 6, 0);
    lv_obj_set_style_pad_ver(s_hdr_sim, 2, 0);
    lv_obj_align_to(s_hdr_sim, s_hdr_can, LV_ALIGN_OUT_LEFT_MID, -8, 0);
    if (!cc_hal_is_simulation()) {
        lv_obj_add_flag(s_hdr_sim, LV_OBJ_FLAG_HIDDEN);
    }
}

static void header_update(lv_timer_t *t)
{
    (void)t;
#ifdef ESP_PLATFORM
    lv_label_set_text(s_hdr_sim, wifi_status());
    lv_obj_remove_flag(s_hdr_sim, LV_OBJ_FLAG_HIDDEN);
#endif
    cc_can_stats_t st;
    cc_hal_can_get_stats(&st);
    lv_obj_t *lbl = lv_obj_get_child(s_hdr_can, 1);
    if (!st.listen_only) {
        lv_label_set_text(lbl,"OBD aktiv");
        lv_obj_set_style_bg_color(s_hdr_can_dot,CC_COL_WARN,0);
    } else if (st.running) {
        lv_label_set_text_fmt(lbl, "CAN %luk  #DC2626 " CC_ICON_SHIELD "#", (unsigned long)(st.bitrate / 1000));
        lv_obj_set_style_bg_color(s_hdr_can_dot, st.frames_per_s ? CC_COL_OK : CC_COL_WARN, 0);
    } else {
        lv_label_set_text(lbl, "CAN aus");
        lv_obj_set_style_bg_color(s_hdr_can_dot, CC_COL_MUTED, 0);
    }
    lv_obj_align_to(s_hdr_sim, s_hdr_can, LV_ALIGN_OUT_LEFT_MID, -8, 0);

    cc_sd_info_t sd;
    cc_hal_sd_get_info(&sd);
    lv_obj_set_style_text_color(s_hdr_sd, sd.mounted ? CC_COL_TEXT : CC_COL_MUTED, 0);

    int h, m, s, d, mo, y;
    if (cc_hal_get_time(&h, &m, &s, &d, &mo, &y)) {
        lv_label_set_text_fmt(s_hdr_clock, "%02d:%02d", h, m);
    } else {
        lv_label_set_text(s_hdr_clock, "--:--");
    }
}

void cc_ui_show(cc_page_t page)
{
#ifdef ESP_PLATFORM
    if (diag_busy()) return;
#endif
    if (page >= CC_PAGE_COUNT) {
        return;
    }
    if (page == CC_PAGE_VEHICLE) {
        cc_log_status_t log;
        cc_hal_log_get_status(&log);
        if (log.active) page = CC_PAGE_LOGGER;
    }
    if (s_page < CC_PAGE_COUNT && s_pages[s_page].destroy) {
        s_pages[s_page].destroy();
    }
    lv_obj_clean(s_content);
    s_page = page;
    const cc_page_desc_t *p = &s_pages[page];

    bool is_menu = (page == CC_PAGE_MENU);
    bool first_select = (page == CC_PAGE_VEHICLE && g_cc.settings.vehicle < 0);
    if (first_select) {
        lv_obj_add_flag(s_hdr_back, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_remove_flag(s_hdr_back, LV_OBJ_FLAG_HIDDEN);
    }
    if (is_menu) {
        lv_label_set_text(s_hdr_icon, g_cc.vehicle ? g_cc.vehicle->icon : CC_ICON_CAR);
        lv_label_set_text(s_hdr_title, g_cc.vehicle ? g_cc.vehicle->title : "Kein Fahrzeug");
        lv_label_set_text(s_hdr_sub, g_cc.vehicle ? g_cc.vehicle->subtitle : "");
    } else {
        lv_label_set_text(s_hdr_icon, p->icon ? p->icon : "");
        lv_label_set_text(s_hdr_title, p->title ? p->title : "");
        lv_label_set_text(s_hdr_sub, p->subtitle ? p->subtitle : "");
    }
    p->create(s_content);
}

void cc_ui_select_vehicle(int id)
{
    const cc_vehicle_profile_t *v = cc_vehicle_get((cc_vehicle_id_t)id);
    if (!v) {
        return;
    }
#ifdef ESP_PLATFORM
    if (!cc_folder_reset()) {
        cc_ui_show(CC_PAGE_LOGGER);
        return;
    }
#endif
    bool first = g_cc.settings.vehicle < 0;
    g_cc.settings.vehicle = id;
    if (first || g_cc.settings.can_bitrate == 0) {
        g_cc.settings.can_bitrate = v->default_bitrate;
    }
    g_cc.vehicle = v;
    cc_hal_settings_save(&g_cc.settings);
    cc_hal_can_start(g_cc.settings.can_bitrate);
    cc_ui_show(CC_PAGE_MENU);
}

void cc_ui_init(void)
{
    lv_display_t *disp = lv_display_get_default();
    /* Default-Theme mit Rot als Primärfarbe – verhindert die blauen LVGL-Standardfarben */
    lv_theme_t *th = lv_theme_default_init(disp, CC_COL_ACCENT, lv_color_hex(0x404040), true, &cc_font_18);
    lv_display_set_theme(disp, th);

    lv_obj_t *scr = lv_screen_active();
    lv_obj_set_style_bg_color(scr, CC_COL_BG, 0);
    lv_obj_set_style_text_font(scr, &cc_font_18, 0);
    lv_obj_set_style_text_color(scr, CC_COL_TEXT, 0);
    lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    cc_hal_settings_load(&g_cc.settings);
    g_cc.vehicle = (g_cc.settings.vehicle >= 0) ? cc_vehicle_get((cc_vehicle_id_t)g_cc.settings.vehicle) : NULL;

    build_header(scr);
    s_content = lv_obj_create(scr);
    lv_obj_set_size(s_content, 800, CC_CONTENT_H);
    lv_obj_set_pos(s_content, 0, CC_HEADER_H);
    lv_obj_set_style_bg_opa(s_content, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(s_content, 0, 0);
    lv_obj_set_style_radius(s_content, 0, 0);
    lv_obj_set_style_pad_all(s_content, 0, 0);
    lv_obj_remove_flag(s_content, LV_OBJ_FLAG_SCROLLABLE);

    lv_timer_create(header_update, 500, NULL);
    header_update(NULL);
    cc_ui_show(CC_PAGE_VEHICLE);
}
