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
#include "scan_view.h"
static unsigned sim_mode;
void sim_scan_mode(unsigned mode){sim_mode=mode;}
void page_dtc_create(lv_obj_t *c) {
    if(sim_mode==2){scan_prompt(c,NULL,NULL);return;}
    scan_view_create(c);
    diag_view v={.phase=2,.protocol=1,.rate=500000,.extended=true,.tx=0x18da10f1,.rx=0x18daf110,.done=560,.total=926,.elapsed_ms=384000,.remaining_ms=256000,.frames=123,.live_ext=true,.live_id=0x18daf110,.dlc=8,.bytes={3,0x7f,0x22,0x31},.positive=18,.negative=23,.timeouts=450,.skipped=69};
    if(sim_mode==1)v=(diag_view){.phase=1,.window=2,.valid=121,.ids=8,.rate=500000,.total=926,.elapsed_ms=22500,.remaining_ms=1163500,.done=9,.frames=121,.live_id=0x123,.dlc=2,.bytes={1,2}};
    scan_view_update(&v);
    cc_label(c,&cc_font_24,CC_COL_TEXT,"SIM · Beispieldaten");
    lv_obj_t *b=cc_button(c,NULL,"Scan abbrechen",true,NULL,NULL);lv_obj_add_state(b,LV_STATE_DISABLED);
}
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
