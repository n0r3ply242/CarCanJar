/* Fahrzeugauswahl und Hauptmenü (3x3) – Gestaltung nach Designreferenz */
#include "cc_ui_priv.h"
#include "cc_version.h"

/* ---------------- Fahrzeugauswahl ---------------- */
static void vehicle_click(lv_event_t *e)
{
    cc_ui_select_vehicle((int)(intptr_t)lv_event_get_user_data(e));
}

void page_vehicle_create(lv_obj_t *c)
{
    for (int i = CC_VEHICLE_OBD2; i < CC_VEHICLE_COUNT; i++) {
        const cc_vehicle_profile_t *v = cc_vehicle_get((cc_vehicle_id_t)i);
        lv_obj_t *card=cc_card(c,0,0);
        cc_button(card,v->icon,"Universal Mercedes",g_cc.settings.vehicle==i,vehicle_click,(void *)(intptr_t)i);
        cc_label(card,&cc_font_24,CC_COL_TEXT2,"CAN / OBD-II");
    }
    cc_notice(c,NULL,CC_FW_VERSION ": Universal-Flächenscan, lesend.",false);
}

/* ---------------- Hauptmenü ---------------- */
typedef struct {
    const char *icon;
    const char *name;
    cc_page_t page;
} tile_t;

static const tile_t s_tiles[] = {
    { CC_ICON_DTC,       "Universal-Flächenscan", CC_PAGE_DTC },
    { CC_ICON_SNIFFER,   "CAN-Sniffer",   CC_PAGE_SNIFFER },
    { CC_ICON_SETTINGS,  "Einstellungen", CC_PAGE_SETTINGS },
};

static void tile_click(lv_event_t *e)
{
    cc_ui_show((cc_page_t)(intptr_t)lv_event_get_user_data(e));
}

void page_menu_create(lv_obj_t *c)
{
    for (int i=0;i<(int)(sizeof(s_tiles)/sizeof(s_tiles[0]));i++) {
        const tile_t *t=&s_tiles[i];
        cc_button(c,t->icon,t->name,t->page==CC_PAGE_DTC,tile_click,(void *)(intptr_t)t->page);
    }
}
