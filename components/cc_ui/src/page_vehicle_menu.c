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
        lv_obj_t *card=cc_card(c,0,0);
        cc_button(card,v->icon,v->title,g_cc.settings.vehicle==i,vehicle_click,(void *)(intptr_t)i);
        cc_label(card,&cc_font_24,CC_COL_TEXT2,v->subtitle);
    }
    cc_notice(c,NULL,"Rot markiert das letzte Profil. W251 liest OBD-Daten erst nach Bestätigung.",false);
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
    for (int i=0;i<9;i++) {
        const tile_t *t=&s_tiles[i];
        cc_button(c,t->icon,t->name,t->page==CC_PAGE_DTC,tile_click,(void *)(intptr_t)t->page);
    }
}
