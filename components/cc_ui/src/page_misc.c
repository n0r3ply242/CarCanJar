/*
 * Seiten mit vorbereiteter Struktur (V0.1.0): Dashboard, Fehlersuche, Steuergeräte,
 * Steuerung, KI-Diagnose, Service. Nicht unterstützte Funktionen sind eindeutig markiert.
 * Es werden keine Fahrzeugdaten erfunden: ohne verifiziertes Signal keine Anzeige.
 */
#include "cc_ui_priv.h"
#include <stdio.h>

static lv_obj_t *two_cols(lv_obj_t *c, lv_obj_t **right)
{
    lv_obj_t *l = cc_scroll_col(c);
    lv_obj_set_size(l, 520, CC_CONTENT_H);
    lv_obj_t *r = cc_scroll_col(c);
    lv_obj_set_size(r, 280, CC_CONTENT_H);
    lv_obj_set_pos(r, 520, 0);
    *right = r;
    return l;
}

void page_dashboard_create(lv_obj_t *c)
{
    lv_obj_t *r;
    lv_obj_t *l = two_cols(c, &r);
    char buf[200];
    snprintf(buf, sizeof(buf), "Für das Profil \"%s\" sind noch keine verifizierten Messwerte hinterlegt. "
             "Es werden nur tatsächlich verfügbare Werte angezeigt – keine Beispiel- oder Schätzwerte.",
             g_cc.vehicle ? g_cc.vehicle->title : "-");
    cc_notice(l, CC_ICON_INFO, buf, true);
    cc_feature_row(l, CC_ICON_DASHBOARD, "Drehzahl", CC_FEAT_PLANNED, "Analoge Anzeige mit Min/Max");
    cc_feature_row(l, CC_ICON_CHART, "Geschwindigkeit", CC_FEAT_PLANNED, "Analoge Anzeige mit Min/Max");
    cc_feature_row(l, CC_ICON_TEMP, "Kühlmitteltemperatur", CC_FEAT_PLANNED, "Balken mit Warnschwelle");
    cc_feature_row(l, CC_ICON_BOOST, "Ladedruck", CC_FEAT_PLANNED, "Balken mit Min/Max");
    cc_feature_row(l, CC_ICON_BATTERY, "Bordspannung", CC_FEAT_PLANNED, "Messweg am Board nicht dokumentiert – offen");
    cc_label(r, &cc_font_18, CC_COL_TEXT, "Datenquellen");
    cc_feature_row(r, CC_ICON_SNIFFER, "Passiv (Broadcast)", CC_FEAT_PLANNED, "Signale aus dem Signal-Labor");
    cc_feature_row(r, CC_ICON_PLUG, "OBD2-Abfrage", CC_FEAT_DISABLED, "Benötigt Senden \xE2\x80\x93 in V0.1.0 gesperrt");
    cc_feature_row(r, CC_ICON_SETTINGS, "Instrumente konfig.", CC_FEAT_PLANNED, NULL);
}

#ifndef ESP_PLATFORM
void page_dtc_create(lv_obj_t *c)
{
    lv_obj_t *r;
    lv_obj_t *l = two_cols(c, &r);
    cc_notice(l, CC_ICON_SHIELD,
        "Fehlerspeicher auslesen erfordert Diagnoseanfragen (Senden auf dem CAN-Bus). "
        "V0.1.0 arbeitet ausschließlich passiv (Listen-only) \xE2\x80\x93 deshalb ist das Auslesen noch gesperrt.", true);
    cc_feature_row(l, CC_ICON_SEARCH, "Fehlerspeicher auslesen", CC_FEAT_DISABLED, "OBD2 Mode 03/07 bzw. UDS 0x19");
    cc_feature_row(l, CC_ICON_BOOK, "OBD2-Codes (SAE J2012)", CC_FEAT_PLANNED, "Lokale deutsche Datenbank auf SD");
    cc_feature_row(l, CC_ICON_ECU, "Herstellerspezifische Codes", CC_FEAT_PLANNED, "nur mit belegbarer Quelle");
    cc_feature_row(l, CC_ICON_CHART, "Freeze-Frame", CC_FEAT_PLANNED, NULL);
    cc_feature_row(l, CC_ICON_SAVE, "Diagnosebericht auf SD", CC_FEAT_PLANNED, NULL);
    cc_feature_row(l, CC_ICON_TRASH, "Fehler löschen", CC_FEAT_DISABLED, "Später, nur kontrolliert mit Bestätigung");
    cc_label(r, &cc_font_18, CC_COL_TEXT, "Hilfen");
    cc_feature_row(r, CC_ICON_AI, "KI-Ursachenanalyse", CC_FEAT_PLANNED, NULL);
    cc_feature_row(r, CC_ICON_LIST, "Prüfanleitungen", CC_FEAT_PLANNED, NULL);
    cc_feature_row(r, CC_ICON_YOUTUBE, "Reparaturvideos", CC_FEAT_PLANNED, "YouTube Data API (Schlüssel nie im Repo)");
    cc_feature_row(r, CC_ICON_QR, "QR-Codes", CC_FEAT_PLANNED, NULL);
}

#endif
void page_ecu_create(lv_obj_t *c)
{
    lv_obj_t *l = cc_scroll_col(c);
    cc_notice(l, CC_ICON_SHIELD,
        "Die Erkennung erreichbarer Steuergeräte benötigt aktive Anfragen (z. B. UDS/KWP). "
        "In V0.1.0 deaktiviert. Passiv sichtbare CAN-IDs zeigt der CAN-Sniffer.", true);
    cc_feature_row(l, CC_ICON_SEARCH, "Steuergeräte-Erkennung", CC_FEAT_DISABLED, "aktive Abfrage nötig");
    cc_feature_row(l, CC_ICON_ECU, "Identifikation (HW/SW-Version)", CC_FEAT_DISABLED, "sofern vom Steuergerät geliefert");
    cc_feature_row(l, CC_ICON_ALERT, "Fehlerstatus je Steuergerät", CC_FEAT_DISABLED, NULL);
    cc_feature_row(l, CC_ICON_CHART, "Verfügbare Messwerte", CC_FEAT_PLANNED, NULL);
    cc_feature_row(l, CC_ICON_BOOK, "Fahrzeugspezifische Protokolle", CC_FEAT_PLANNED, "Auswertung ODX/PDX mit mercedes-benz/odxtools am PC");
}

void page_control_create(lv_obj_t *c)
{
    lv_obj_t *l = cc_scroll_col(c);
    cc_notice(l, CC_ICON_LOCK,
        "Aktive CAN-Steuerung ist deaktiviert. Die Firmware enthält in V0.1.0 keine Sendefunktion. "
        "Stellgliedtests folgen nur mit Sicherheitsfreigabe und getrenntem Prüfstandmodus.", true);
    cc_feature_row(l, CC_ICON_LIST, "Gespeicherte Funktionen", CC_FEAT_DISABLED, NULL);
    cc_feature_row(l, CC_ICON_CONTROL, "Manuelle Bedienoberfläche", CC_FEAT_DISABLED, NULL);
    cc_feature_row(l, CC_ICON_HISTORY, "Statusrückmeldung", CC_FEAT_PLANNED, NULL);
    cc_feature_row(l, CC_ICON_SHIELD, "Sicherheitsfreigabe", CC_FEAT_PLANNED, "Zweistufige Bestätigung");
    cc_feature_row(l, CC_ICON_LAB, "Prüfstandmodus", CC_FEAT_PLANNED, "nur isolierter CAN-Prüfstand, getrennt von Fahrzeugdiagnose");
}

void page_ai_create(lv_obj_t *c)
{
    lv_obj_t *l = cc_scroll_col(c);
    cc_notice(l, CC_ICON_ROBOT,
        "Modulare Schnittstelle vorbereitet. Die KI darf keine eigenständigen CAN-Steuerbefehle ausführen "
        "\xE2\x80\x93 sie erhält nur lesenden Zugriff auf Daten.", false);
    cc_feature_row(l, CC_ICON_DTC, "Fehlercodeanalyse", CC_FEAT_PLANNED, NULL);
    cc_feature_row(l, CC_ICON_CHART, "Live-Daten auswerten", CC_FEAT_PLANNED, NULL);
    cc_feature_row(l, CC_ICON_SNIFFER, "CAN-Aufzeichnungen analysieren", CC_FEAT_PLANNED, NULL);
    cc_feature_row(l, CC_ICON_LAB, "Signalaufnahmen vergleichen", CC_FEAT_PLANNED, NULL);
    cc_feature_row(l, CC_ICON_TERMINAL, "MCP-Server / KI am PC (USB)", CC_FEAT_PLANNED, NULL);
}

void page_service_create(lv_obj_t *c)
{
    lv_obj_t *l = cc_scroll_col(c);
    cc_notice(l, CC_ICON_INFO, "Fahrzeugspezifische Servicefunktionen sind noch nicht unterstützt.", false);
    cc_feature_row(l, CC_ICON_BOOK, "Wartungsinformationen", CC_FEAT_PLANNED, NULL);
    cc_feature_row(l, CC_ICON_CALENDAR, "Serviceintervalle", CC_FEAT_PLANNED, NULL);
    cc_feature_row(l, CC_ICON_WRENCH, "Diagnosefunktionen", CC_FEAT_DISABLED, "benötigen aktive Kommunikation");
    cc_feature_row(l, CC_ICON_FILE, "Reparaturdokumentation", CC_FEAT_PLANNED, NULL);
}
