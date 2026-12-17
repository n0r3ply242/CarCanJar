/*
 * LVGL-9-Anbindung an das RGB-Panel (esp_lcd) und den GT911-Touch.
 * Basis: ESP-IDF v5.5 examples/peripherals/lcd/rgb_panel (SPDX CC0-1.0) –
 * Direct-Mode mit zwei PSRAM-Framebuffern (tearing-frei).
 */
#pragma once
#include <stdbool.h>
#include "esp_err.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_touch.h"
#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Startet LVGL (Task auf Core 1). Panel muss mit 2 Framebuffern angelegt sein. */
esp_err_t cc_lvgl_port_init(esp_lcd_panel_handle_t panel, esp_lcd_touch_handle_t touch);
/** LVGL-API-Sperre: vor jedem LVGL-Aufruf aus anderen Tasks nehmen. */
bool cc_lvgl_lock(int timeout_ms);
void cc_lvgl_unlock(void);

#ifdef __cplusplus
}
#endif
