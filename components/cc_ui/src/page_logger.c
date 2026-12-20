/* Datenlogger – Aufzeichnung von CAN-Rohdaten auf microSD (SavvyCAN-CSV) */
#include "cc_ui_priv.h"
#include <stdio.h>
#include <inttypes.h>
#include <string.h>

#define MAX_FILES 40

static struct {
    lv_obj_t *l_state, *l_info, *btn, *list;
    bool failed;
    lv_timer_t *timer;
} G;

static void refresh_files(void)
{
    static char names[MAX_FILES][32];
    static uint64_t sizes[MAX_FILES];
    lv_obj_clean(G.list);
    int n = cc_hal_log_list(names, sizes, MAX_FILES);
    if (n <= 0) {
        cc_label(G.list, &cc_font_14, CC_COL_TEXT2, "Keine Aufzeichnungen vorhanden.");
        return;
    }
    char sz[24];
    for (int i = 0; i < n; i++) {
        cc_format_bytes(sz, sizeof(sz), sizes[i]);
        lv_obj_t *l = cc_label(G.list, &cc_font_18, CC_COL_TEXT, "");
        lv_label_set_text_fmt(l, CC_ICON_FILE "  %s   #A3A3A3 %s#", names[i], sz);
        lv_label_set_recolor(l, true);
    }
}

static void update(lv_timer_t *t)
{
    (void)t;
    cc_log_status_t ls;
    cc_sd_info_t sd;
    char a[24], b[24], fr[24];
    cc_hal_log_get_status(&ls);
    cc_hal_sd_get_info(&sd);
    if (ls.active) {
        cc_format_bytes(a, sizeof(a), ls.bytes);
        cc_format_thousands(fr, sizeof(fr), ls.frames);
        const char *base = strrchr(ls.path, '/');
        lv_label_set_text_fmt(G.l_state, "#DC2626 " CC_ICON_REC "# Aufzeichnung läuft: %s", base ? base + 1 : ls.path);
        lv_label_set_text_fmt(G.l_info, "Dauer %02lu:%02lu:%02lu  \xE2\x80\xA2  %s  \xE2\x80\xA2  %s Frames  \xE2\x80\xA2  Marker %lu  \xE2\x80\xA2  verloren %lu",
                              (unsigned long)(ls.duration_s / 3600), (unsigned long)(ls.duration_s / 60 % 60),
                              (unsigned long)(ls.duration_s % 60), a, fr, (unsigned long)ls.markers, (unsigned long)ls.dropped);
        cc_button_set(G.btn, CC_ICON_STOP, "Aufzeichnung stoppen", true);
    } else {
        lv_label_set_text(G.l_state, sd.mounted ? CC_ICON_SD "  SD-Karte bereit" : CC_ICON_SD "  Keine SD-Karte eingebunden");
        if (G.failed) {
            lv_label_set_text(G.l_info, "Start fehlgeschlagen. Karte und Speicher prüfen.");
        } else if (sd.mounted) {
            cc_format_bytes(a, sizeof(a), sd.free_bytes);
            cc_format_bytes(b, sizeof(b), sd.total_bytes);
#ifdef ESP_PLATFORM
            lv_label_set_text_fmt(G.l_info, "%s  |  %s frei\n%s", *cc_folder_name() ? cc_folder_name() : "Bitte FIN eingeben", a, cc_report_status());
#else
            lv_label_set_text_fmt(G.l_info, "Frei %s von %s  \xE2\x80\xA2  Format: SavvyCAN GVRET-CSV", a, b);
#endif
        } else {
            lv_label_set_text(G.l_info, "FAT32-formatierte Karte einlegen und in Einstellungen \xE2\x80\xBA SD-Karte neu einbinden. Es wird nie automatisch formatiert.");
        }
        cc_button_set(G.btn, CC_ICON_REC, "Aufzeichnung starten", false);
    }
}

static void rec_cb(lv_event_t *e)
{
    (void)e;
    cc_log_status_t ls;
    cc_hal_log_get_status(&ls);
    if (ls.active) {
        cc_hal_log_stop();
        refresh_files();
    } else {
#ifdef ESP_PLATFORM
        if (!*cc_folder_name()) {
            cc_ui_show(CC_PAGE_FIN);
            return;
        }
#endif
        G.failed = !cc_hal_log_start();
        if (G.failed) {
            lv_label_set_text(G.l_info, "Start fehlgeschlagen. Karte und Speicher prüfen.");
            return;
        }
    }
    update(NULL);
}

static void refresh_cb(lv_event_t *e)
{
    (void)e;
    refresh_files();
}

void page_logger_create(lv_obj_t *c)
{
    G.failed = false;
    lv_obj_t *card = cc_card(c, 776, 100);
    lv_obj_set_pos(card, 12, 10);
    G.l_state = cc_label(card, &cc_font_18, CC_COL_TEXT, "");
    lv_label_set_recolor(G.l_state, true);
    G.l_info = cc_label(card, &cc_font_14, CC_COL_TEXT2, "");
    lv_obj_set_width(G.l_info, 470);
    lv_label_set_long_mode(G.l_info, LV_LABEL_LONG_MODE_WRAP);
    lv_obj_align(G.l_info, LV_ALIGN_TOP_LEFT, 0, 30);
    G.btn = cc_button(card, CC_ICON_REC, "Aufzeichnung starten", false, rec_cb, NULL);
    lv_obj_set_width(G.btn, 270);
    lv_obj_align(G.btn, LV_ALIGN_RIGHT_MID, 0, 0);

    lv_obj_t *lh = cc_label(c, &cc_font_18, CC_COL_TEXT, CC_ICON_LIST "  Aufzeichnungen");
    lv_obj_set_pos(lh, 14, 122);
    lv_obj_t *rb = cc_button(c, CC_ICON_RESET, "Aktualisieren", false, refresh_cb, NULL);
    lv_obj_set_size(rb, 190, 44);
    lv_obj_set_pos(rb, 322, 114);

    G.list = lv_obj_create(c);
    lv_obj_set_size(G.list, 500, 236);
    lv_obj_set_pos(G.list, 12, 168);
    lv_obj_set_style_bg_color(G.list, CC_COL_SURFACE, 0);
    lv_obj_set_style_border_color(G.list, CC_COL_BORDER, 0);
    lv_obj_set_style_radius(G.list, 10, 0);
    lv_obj_set_flex_flow(G.list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(G.list, 8, 0);

    lv_obj_t *col = lv_obj_create(c);
    lv_obj_set_size(col, 268, 300);
    lv_obj_set_pos(col, 520, 116);
    lv_obj_set_style_bg_opa(col, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(col, 0, 0);
    lv_obj_set_style_pad_all(col, 0, 0);
    lv_obj_set_style_pad_row(col, 6, 0);
    lv_obj_set_flex_flow(col, LV_FLEX_FLOW_COLUMN);
#ifdef ESP_PLATFORM
    cc_button(col, CC_ICON_CAR, "FIN / Ordner", false, extra_open, (void *)CC_PAGE_FIN);
    cc_button(col, CC_ICON_SD, "SD durchsuchen", false, files_begin, NULL);
    cc_notice(col, CC_ICON_INFO, "Beim Stoppen wird der TXT-Bericht zur CSV gespeichert.", false);
#else
    cc_feature_row(col, CC_ICON_SNIFFER, "CAN-Rohdaten", CC_FEAT_OK, NULL);
    cc_feature_row(col, CC_ICON_EXPORT, "SavvyCAN-CSV", CC_FEAT_OK, NULL);
    cc_feature_row(col, CC_ICON_CHART, "Messwerte (CSV)", CC_FEAT_PLANNED, NULL);
    cc_feature_row(col, CC_ICON_USB, "USB-Übertragung", CC_FEAT_PLANNED, NULL);
    cc_feature_row(col, CC_ICON_WIFI, "WLAN-Übertragung", CC_FEAT_PLANNED, NULL);

#endif
    refresh_files();
    update(NULL);
    G.timer = lv_timer_create(update, 500, NULL);
}

void page_logger_destroy(void)
{
    if (G.timer) lv_timer_delete(G.timer);
    G.timer = NULL;
}
