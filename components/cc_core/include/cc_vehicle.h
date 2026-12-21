/*
 * CarCanJar – Fahrzeugprofile.
 *
 * WICHTIG: Es werden KEINE erfundenen Fahrzeugdaten hinterlegt. Signale/Steuergeräte
 * werden erst eingetragen, wenn sie aus einer belegbaren Quelle oder einer eigenen,
 * dokumentierten Messung (Signal-Labor) stammen. Siehe docs/CAN.md.
 */
#pragma once
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    CC_VEHICLE_W639 = 0,
    CC_VEHICLE_W251,
    CC_VEHICLE_OBD2,
    CC_VEHICLE_COUNT
} cc_vehicle_id_t;

/** Herkunft einer Information – Pflichtfeld für jedes Signal. */
typedef enum {
    CC_SRC_STANDARD = 0,   /**< Norm (z. B. SAE J1979 / ISO 15031-5) */
    CC_SRC_MEASURED,       /**< eigene Messung im Signal-Labor (mit Aufnahme belegt) */
    CC_SRC_COMMUNITY,      /**< öffentliche Quelle, nicht selbst verifiziert */
} cc_source_t;

typedef struct {
    const char *name;        /**< z. B. "Motordrehzahl" */
    uint32_t    can_id;
    bool        ext;
    uint8_t     start_bit;
    uint8_t     length;
    float       factor;
    float       offset;
    const char *unit;
    cc_source_t source;
    const char *source_ref;  /**< Quellenangabe / Aufnahmedatei */
} cc_signal_def_t;

typedef struct {
    cc_vehicle_id_t id;
    const char *key;          /**< stabiler Schlüssel für NVS/Dateien */
    const char *title;        /**< "Mercedes W639" */
    const char *subtitle;     /**< "Vito / Viano · Baujahr 2012/2013" */
    const char *icon;         /**< UTF-8-Icon (cc_icons.h) */
    uint32_t    default_bitrate; /**< Startwert, in Einstellungen änderbar */
    const char *bitrate_note; /**< Begründung/Quelle des Startwerts */
    const cc_signal_def_t *signals;
    uint32_t    signal_count;
    const char *status_note;  /**< Hinweis zum Datenstand */
} cc_vehicle_profile_t;

bool cc_vehicle_folder(cc_vehicle_id_t id, const char *vin, char out[32]);
const cc_vehicle_profile_t *cc_vehicle_get(cc_vehicle_id_t id);
const cc_vehicle_profile_t *cc_vehicle_by_key(const char *key);

#ifdef __cplusplus
}
#endif
