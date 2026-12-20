/*
 * CarCanJar – Benutzeroberfläche (LVGL 9), plattformunabhängig.
 * Läuft identisch auf der Hardware (ToCa) und im PC-Simulator.
 */
#pragma once
#ifdef __cplusplus
extern "C" {
#endif

/** UI aufbauen. Vorher: lv_init + Display + Eingabe registriert. LVGL-Sperre muss gehalten werden. */
void cc_ui_init(void);

typedef enum {
    CC_PAGE_VEHICLE = 0,
    CC_PAGE_MENU,
    CC_PAGE_DASHBOARD,
    CC_PAGE_DTC,
    CC_PAGE_ECU,
    CC_PAGE_CONTROL,
    CC_PAGE_SNIFFER,
    CC_PAGE_LOGGER,
    CC_PAGE_AI,
    CC_PAGE_SERVICE,
    CC_PAGE_SETTINGS,
    CC_PAGE_LAB,
#ifdef ESP_PLATFORM
    CC_PAGE_WIFI, CC_PAGE_FIN, CC_PAGE_FILES,
#endif
    CC_PAGE_COUNT
} cc_page_t;

void cc_ui_show(cc_page_t page);
/** Fahrzeugprofil wählen (speichert Einstellung, startet CAN, zeigt Hauptmenü). */
void cc_ui_select_vehicle(int id);

#ifdef __cplusplus
}
#endif
