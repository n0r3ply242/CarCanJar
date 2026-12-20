/* ToCa 480 x 800 */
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
lv_font_t cc_body;
static lv_obj_t *back, *status, *clock_label, *title;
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
    [CC_PAGE_WIFI] = { "WLAN", "2,4 GHz", CC_ICON_WIFI, CC_PAGE_SETTINGS, page_wifi, wifi_close_page },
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
    lv_obj_set_flex_flow(scr,LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(scr,0,0);
    lv_obj_t *h=cc_card(scr,0,0);
    lv_obj_set_height(h,CC_HEADER_H);
    lv_obj_set_style_pad_all(h,6,0);
    lv_obj_set_style_pad_hor(h,16,0);
    lv_obj_set_style_pad_row(h,6,0);
    lv_obj_t *row=cc_scroll_col(h);
    lv_obj_set_flex_flow(row,LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row,LV_FLEX_ALIGN_SPACE_BETWEEN,LV_FLEX_ALIGN_CENTER,LV_FLEX_ALIGN_CENTER);
    back=cc_button(row,NULL,"Zurück",false,back_cb,NULL);
    lv_obj_set_width(back,152);
    title=cc_label(row,&cc_body,CC_COL_TEXT,"ToCa");
    lv_obj_set_width(title,106);
    clock_label=cc_label(row,&cc_font_32,CC_COL_TEXT,"--:--");
    lv_obj_set_width(clock_label,124);
    status=cc_label(h,&cc_font_24,CC_COL_TEXT2,"");
}

static void header_update(lv_timer_t *t)
{
    (void)t;
    cc_sd_info_t sd;
    cc_hal_sd_get_info(&sd);
    cc_can_stats_t can;
    cc_hal_can_get_stats(&can);
#ifdef ESP_PLATFORM
    const char *net=wifi_status();
#else
    const char *net="SIM";
#endif
    lv_label_set_text_fmt(status,"%s  |  SD %s  |  %s",net,sd.mounted?"OK":"-",!can.listen_only?"OBD aktiv":can.running?"CAN":"CAN aus");
    int h,m,s,d,mo,y;
    if (cc_hal_get_time(&h,&m,&s,&d,&mo,&y)) lv_label_set_text_fmt(clock_label,"%02d:%02d",h,m);
    else lv_label_set_text(clock_label,"--:--");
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

    lv_obj_scroll_to_y(s_content,0,LV_ANIM_OFF);
    if (page==CC_PAGE_VEHICLE && !g_cc.vehicle) lv_obj_add_flag(back,LV_OBJ_FLAG_HIDDEN);
    else lv_obj_remove_flag(back,LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(title,g_cc.vehicle ? (g_cc.vehicle->id==CC_VEHICLE_W251?"W251":g_cc.vehicle->id==CC_VEHICLE_W639?"W639":"OBD2"):"ToCa");
    if (page!=CC_PAGE_DTC) cc_label(s_content,&cc_font_32,CC_COL_TEXT,p->title?p->title:"Hauptmenü");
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
    cc_body=lv_font_montserrat_28;
    cc_body.fallback=&cc_font_24;
    lv_display_t *disp = lv_display_get_default();
    /* Default-Theme mit Rot als Primärfarbe – verhindert die blauen LVGL-Standardfarben */
    lv_theme_t *th = lv_theme_default_init(disp, CC_COL_ACCENT, lv_color_hex(0x404040), true, &cc_body);
    lv_display_set_theme(disp, th);

    lv_obj_t *scr = lv_screen_active();
    lv_obj_set_style_bg_color(scr, CC_COL_BG, 0);
    lv_obj_set_style_text_font(scr, &cc_body, 0);
    lv_obj_set_style_text_color(scr, CC_COL_TEXT, 0);
    lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    cc_hal_settings_load(&g_cc.settings);
    g_cc.vehicle = (g_cc.settings.vehicle >= 0) ? cc_vehicle_get((cc_vehicle_id_t)g_cc.settings.vehicle) : NULL;

#ifdef ESP_PLATFORM
    wifi_restore();
#endif
    build_header(scr);
    s_content = lv_obj_create(scr);
    lv_obj_set_size(s_content,lv_pct(100),CC_CONTENT_H);
    lv_obj_set_flex_flow(s_content,LV_FLEX_FLOW_COLUMN);
    lv_obj_set_scroll_dir(s_content,LV_DIR_VER);
    lv_obj_set_style_pad_all(s_content,16,0);
    lv_obj_set_style_pad_row(s_content,14,0);
    lv_obj_set_style_border_width(s_content,0,0);
    lv_obj_set_style_bg_opa(s_content,LV_OPA_TRANSP,0);
    lv_timer_create(header_update, 500, NULL);
    header_update(NULL);
    cc_ui_show(CC_PAGE_VEHICLE);
}
