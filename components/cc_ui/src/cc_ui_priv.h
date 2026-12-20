/* CarCanJar UI – interne Schnittstellen zwischen den Seiten */
#pragma once
#include "lvgl.h"
#include "cc_ui.h"
#include "cc_hal.h"
#include "cc_icons.h"
#include "cc_vehicle.h"

/* ---------- Verbindliche Farbgebung (NIEMALS Blau) ---------- */
#define CC_COL_BG        lv_color_hex(0x090909)
#define CC_COL_SURFACE   lv_color_hex(0x171717)
#define CC_COL_SURFACE2  lv_color_hex(0x222222)
#define CC_COL_BORDER    lv_color_hex(0x333333)
#define CC_COL_ACCENT    lv_color_hex(0xDC2626)
#define CC_COL_ACCENT_DK lv_color_hex(0x7F1D1D)
#define CC_COL_TEXT      lv_color_hex(0xFFFFFF)
#define CC_COL_TEXT2     lv_color_hex(0xA3A3A3)
#define CC_COL_MUTED     lv_color_hex(0xBBBBBB)
#define CC_COL_OK        lv_color_hex(0x22C55E)  /* Grün nur für Statuspunkte */
#define CC_COL_WARN      lv_color_hex(0xF59E0B)  /* Bernstein für Hinweise */

LV_FONT_DECLARE(cc_font_14)
LV_FONT_DECLARE(cc_font_18)
LV_FONT_DECLARE(cc_font_24)
LV_FONT_DECLARE(cc_font_32)
LV_FONT_DECLARE(cc_font_48)
LV_FONT_DECLARE(cc_icons_44)

#define CC_HEADER_H 128
extern lv_font_t cc_body;
#define CC_CONTENT_H (800 - CC_HEADER_H)

/* Gemeinsamer Zustand */
typedef struct {
    cc_settings_t settings;
    const cc_vehicle_profile_t *vehicle;
} cc_ui_state_t;
extern cc_ui_state_t g_cc;

/* Seiten-Schnittstelle */
typedef struct {
    const char *title;
    const char *subtitle;
    const char *icon;
    cc_page_t   parent;
    void (*create)(lv_obj_t *content);
    void (*destroy)(void);
} cc_page_desc_t;

/* Seiten */
void page_vehicle_create(lv_obj_t *c);
void page_menu_create(lv_obj_t *c);
void page_sniffer_create(lv_obj_t *c);
void page_sniffer_destroy(void);
void page_lab_create(lv_obj_t *c);
void page_logger_create(lv_obj_t *c);
void page_logger_destroy(void);
void page_settings_create(lv_obj_t *c);
void page_settings_destroy(void);
void page_dashboard_create(lv_obj_t *c);
void page_dtc_create(lv_obj_t *c);
void page_ecu_create(lv_obj_t *c);
void page_control_create(lv_obj_t *c);
void page_ai_create(lv_obj_t *c);
void page_service_create(lv_obj_t *c);

/* Bausteine (cc_widgets.c) */
lv_obj_t *cc_card(lv_obj_t *parent, int32_t w, int32_t h);
lv_obj_t *cc_label(lv_obj_t *parent, const lv_font_t *font, lv_color_t col, const char *txt);
/** Großer Touch-Button (min. 56 px hoch) mit Icon + Text. accent=true -> rot gefüllt. */
lv_obj_t *cc_button(lv_obj_t *parent, const char *icon, const char *text, bool accent,
                    lv_event_cb_t cb, void *user);
void      cc_button_set(lv_obj_t *btn, const char *icon, const char *text, bool accent);
/** Status-Chip: "Verfügbar" / "Geplant" / "Deaktiviert". */
typedef enum { CC_FEAT_OK, CC_FEAT_PLANNED, CC_FEAT_DISABLED } cc_feat_t;
lv_obj_t *cc_feature_row(lv_obj_t *parent, const char *icon, const char *name, cc_feat_t st, const char *note);
lv_obj_t *cc_notice(lv_obj_t *parent, const char *icon, const char *text, bool accent);
/** Scrollbare Spalte, füllt den Inhaltsbereich. */
lv_obj_t *cc_scroll_col(lv_obj_t *parent);
void cc_format_bytes(char *buf, size_t len, uint64_t bytes);
void cc_format_thousands(char *buf, size_t len, uint64_t v);

#ifdef ESP_PLATFORM
#include "cc_storage.h"
const char *wifi_status(void);
void page_wifi(lv_obj_t *c);
void page_fin(lv_obj_t *c);
void page_files(lv_obj_t *c);
void extra_open(lv_event_t *e);
void wifi_off(void);
bool wifi_join(const char *, const char *);
void files_begin(lv_event_t *e);
#endif

#ifdef ESP_PLATFORM
void wifi_restore(void);
void wifi_close_page(void);
const char *wifi_known(unsigned i);
bool wifi_recall(unsigned i);
bool wifi_forget(unsigned i);
bool wifi_search(void);
int wifi_collect(void);
const char *wifi_found(unsigned i,int *db);
#endif
