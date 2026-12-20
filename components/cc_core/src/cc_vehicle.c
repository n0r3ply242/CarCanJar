#include "cc_vehicle.h"
#include <string.h>

/* Icons aus Font Awesome 5.9 (siehe cc_ui/include/cc_icons.h) als UTF-8 */
#define ICON_VAN  "\xEF\x96\xB6" /* U+F5B6 shuttle-van */
#define ICON_CAR  "\xEF\x86\xB9" /* U+F1B9 car */
#define ICON_PLUG "\xEF\x87\xA6" /* U+F1E6 plug */

/*
 * Startwert Bitrate 500 kbit/s:
 * ISO 15765-4 erlaubt für OBD-on-CAN 250 oder 500 kbit/s. 500 kbit/s ist nur ein Startwert
 * und NICHT für die einzelnen Fahrzeuge verifiziert. Am Fahrzeug prüfen (Listen-only: falsche
 * Bitrate erzeugt nur Busfehler-Zähler beim Empfänger, sendet aber nichts).
 */
#define BITRATE_NOTE "Startwert gem. ISO 15765-4 (250/500 kbit/s) – fahrzeugspezifisch nicht verifiziert"

static const cc_vehicle_profile_t s_profiles[CC_VEHICLE_COUNT] = {
    [CC_VEHICLE_W639] = {
        .id = CC_VEHICLE_W639, .key = "w639",
        .title = "Mercedes W639",
        .subtitle = "Vito / Viano \xE2\x80\xA2 Baujahr 2012/2013",
        .icon = ICON_VAN,
        .default_bitrate = 500000, .bitrate_note = BITRATE_NOTE,
        .signals = NULL, .signal_count = 0,
        .status_note = "Noch keine verifizierten CAN-Signale hinterlegt (Signal-Labor folgt).",
    },
    [CC_VEHICLE_W251] = {
        .id = CC_VEHICLE_W251, .key = "w251",
        .title = "Mercedes W251",
        .subtitle = "R-Klasse \xE2\x80\xA2 Baujahr 2008",
        .icon = ICON_CAR,
        .default_bitrate = 500000, .bitrate_note = BITRATE_NOTE,
        .signals = NULL, .signal_count = 0,
        .status_note = "Noch keine verifizierten CAN-Signale hinterlegt (Signal-Labor folgt).",
    },
    [CC_VEHICLE_OBD2] = {
        .id = CC_VEHICLE_OBD2, .key = "obd2",
        .title = "Universal OBD2",
        .subtitle = "Standard-OBD2 (ISO 15765-4 CAN)",
        .icon = ICON_PLUG,
        .default_bitrate = 500000, .bitrate_note = BITRATE_NOTE,
        .signals = NULL, .signal_count = 0,
        .status_note = "OBD2-Abfragen (SAE J1979) benötigen Senden – in V0.1.0 deaktiviert (Listen-only).",
    },
};

const cc_vehicle_profile_t *cc_vehicle_get(cc_vehicle_id_t id)
{
    if ((unsigned)id >= CC_VEHICLE_COUNT) {
        return NULL;
    }
    return &s_profiles[id];
}

const cc_vehicle_profile_t *cc_vehicle_by_key(const char *key)
{
    for (int i = 0; i < CC_VEHICLE_COUNT; i++) {
        if (key && strcmp(key, s_profiles[i].key) == 0) {
            return &s_profiles[i];
        }
    }
    return NULL;
}

#include <ctype.h>
bool cc_vehicle_folder(cc_vehicle_id_t id, const char *vin, char out[32])
{
    const cc_vehicle_profile_t *v = cc_vehicle_get(id);
    if (!v || !vin || strlen(vin) != 17 || strlen(v->key) > 13) return false;
    size_t i = 0;
    for (; v->key[i]; i++) {
        if (!isalnum((unsigned char)v->key[i])) return false;
        out[i] = toupper((unsigned char)v->key[i]);
    }
    out[i++] = '_';
    for (; *vin; vin++) {
        int c = toupper((unsigned char)*vin);
        if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) || strchr("IOQ", c)) return false;
        out[i++] = (char)c;
    }
    out[i] = 0;
    return true;
}
