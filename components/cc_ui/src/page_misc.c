#include "cc_ui_priv.h"
static void faults(lv_event_t *e) { (void)e; cc_ui_show(CC_PAGE_DTC); }
void page_dashboard_create(lv_obj_t *c)
{
#ifdef ESP_PLATFORM
    if (g_cc.vehicle && g_cc.vehicle->id==CC_VEHICLE_W251) {
        cc_button(c,CC_ICON_DTC,"Fehlerspeicher öffnen",true,faults,NULL);
        cc_feature_row(c,NULL,"OBD-II-Leseabfrage",CC_FEAT_OK,"W251 · 11 Bit · 500 kbit/s");
        cc_feature_row(c,NULL,"Fahrzeugkompatibilität",CC_FEAT_PLANNED,"Nur Antworten aus einem Scan bestätigen die Verbindung.");
    } else
#endif
    cc_button(c,NULL,"Diagnosestatus",false,faults,NULL);
    cc_feature_row(c,NULL,"Live-Messwerte",CC_FEAT_DISABLED,"Standbilder erscheinen im Diagnosebericht, wenn das Fahrzeug sie liefert.");
}
#ifndef ESP_PLATFORM
void page_dtc_create(lv_obj_t *c) { cc_notice(c,NULL,"Simulation ohne Fahrzeugverbindung",false); }
#endif
void page_ecu_create(lv_obj_t *c)
{
    cc_button(c,NULL,"Antworten im Scan ansehen",false,faults,NULL);
    cc_feature_row(c,NULL,"Steuergeräte-Zuordnung",CC_FEAT_PLANNED,"Antwort-IDs allein belegen keine Funktion.");
    cc_feature_row(c,NULL,"SRS und Kilometerstände",CC_FEAT_DISABLED,"Keine verifizierten Fahrzeugkennungen.");
}
void page_control_create(lv_obj_t *c) { cc_feature_row(c,NULL,"Stellglieder und Codierung",CC_FEAT_DISABLED,NULL); }
void page_ai_create(lv_obj_t *c) { cc_feature_row(c,NULL,"KI-Diagnose",CC_FEAT_DISABLED,NULL); }
void page_service_create(lv_obj_t *c) { cc_feature_row(c,NULL,"Servicefunktionen",CC_FEAT_DISABLED,NULL); }
