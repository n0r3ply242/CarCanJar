/*
 * CarCanJar – SD-Karte und CAN-Datenlogger.
 * Dateien: /sdcard/<Profil>_<FIN>/can_NNNN.csv  (SavvyCAN GVRET-CSV)
 *          /sdcard/<Profil>_<FIN>/can_NNNN_marker.csv (Ereignismarker: Zeitstempel,Text)
 */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"
#include "cc_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t cc_storage_init(void);      /**< SD mounten (ohne Formatierung) */
bool      cc_storage_remount(void);
void      cc_storage_get_info(cc_sd_info_t *out);

#include "cc_vehicle.h"
bool cc_folder_select(cc_vehicle_id_t id, const char *vin);
bool cc_folder_reset(void);
const char *cc_folder_name(void);
const char *cc_report_status(void);
bool cc_logger_start(void);
void cc_logger_stop(void);
void cc_logger_get_status(cc_log_status_t *out);
bool cc_logger_marker(const char *label);
int  cc_logger_list(char names[][32], uint64_t *sizes, int max);

#ifdef __cplusplus
}
#endif
