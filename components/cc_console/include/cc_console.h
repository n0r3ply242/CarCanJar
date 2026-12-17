/*
 * CarCanJar – USB-Debug-Konsole (USB-Serial-JTAG, ESP-IDF esp_console REPL).
 * Befehle: help, info, can, can_start <bitrate>, can_stop, can_table, stream on|off,
 *          sd, log_start, log_stop, marker <text>, ls
 * Es gibt KEINEN Sendebefehl für CAN.
 */
#pragma once
#include <stdbool.h>
#include "esp_err.h"

esp_err_t cc_console_start(void);
/** Textausgabe empfangener CAN-Frames ein/aus. */
void cc_console_set_stream(bool on);
