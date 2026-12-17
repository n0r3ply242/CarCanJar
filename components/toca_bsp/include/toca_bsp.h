/*
 * ToCa Board-Support-Paket.
 * Abgeleitet aus den offiziellen Waveshare-ESP-IDF-Beispielen (Lizenz: Apache-2.0 bzw. CC0)
 * – siehe docs/SOURCES.md. Kernänderung: CH422G-Ausgänge werden über ein Schattenregister
 *   verwaltet, damit SD-CS, Backlight und Touch-Reset sich nicht gegenseitig überschreiben
 *   (die Originalbeispiele schreiben jeweils das komplette Register).
 */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_touch.h"
#include "sdmmc_cmd.h"
#include "toca_pins.h"

#ifdef __cplusplus
extern "C" {
#endif

#define TOCA_SD_MOUNT_POINT "/sdcard"

esp_err_t toca_bsp_i2c_init(void);
/** Setzt/löscht Bits im CH422G-Ausgaberegister (Schattenregister, threadsicher). */
esp_err_t toca_exio_write(uint8_t mask, bool level);
uint8_t   toca_exio_get_shadow(void);

/** RGB-Panel anlegen. fb_count = 1 oder 2 (2 = Direct-Mode-Doppelpuffer, tearing-frei). */
esp_err_t toca_bsp_lcd_init(uint8_t fb_count, esp_lcd_panel_handle_t *panel);
esp_err_t toca_bsp_touch_init(esp_lcd_touch_handle_t *touch);
esp_err_t toca_bsp_backlight(bool on);

/** SD-Karte mounten. Formatiert NIE automatisch. */
esp_err_t toca_bsp_sd_mount(sdmmc_card_t **out_card);
esp_err_t toca_bsp_sd_unmount(void);
sdmmc_card_t *toca_bsp_sd_card(void);

#ifdef __cplusplus
}
#endif
