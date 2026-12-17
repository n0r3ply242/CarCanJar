/*
 * ToCa = Waveshare ESP32-S3-Touch-LCD-4.3B(-BOX) – Pinbelegung.
 *
 * Quellen (Stand 2026-12-17):
 *  [WS-GH]  https://github.com/waveshareteam/ESP32-S3-Touch-LCD-4.3B  (Commit 9e1e8e3)
 *           examples/ESP-IDF/09_lvgl_v9_demo/components/waveshare_rgb_lcd_port.h  (LCD, I2C)
 *           examples/ESP-IDF/07_TWAIreceive/sdkconfig.defaults                     (CAN 15/16)
 *           examples/ESP-IDF/03_SD_Test/sdkconfig.defaults                         (SD 11/12/13)
 *           examples/ESP-IDF/05_IO_Test/lib/CH422G/CH422G.h                        (EXIO-Belegung)
 *           examples/Arduino/libraries/ESP32_Display_Panel/.../BOARD_WAVESHARE_ESP32_S3_TOUCH_LCD_4_3_B.h
 *  [WS-DOC] https://docs.waveshare.com/ESP32-S3-Touch-LCD-4.3B (Pinout-Tabelle)
 */
#pragma once

/* ---------- I2C (CH422G, GT911, RTC PCF85063A) [WS-GH][WS-DOC] ---------- */
#define TOCA_I2C_PORT        0
#define TOCA_I2C_SDA         8
#define TOCA_I2C_SCL         9
#define TOCA_I2C_FREQ_HZ     400000

/* ---------- CH422G IO-Expander [WS-GH CH422G.h] ---------- */
#define TOCA_CH422G_ADDR_MODE   0x24   /* Systemparameter-Register (Befehl als Adresse) */
#define TOCA_CH422G_ADDR_OUT    0x38   /* IO7..IO0 Ausgaberegister */
#define TOCA_CH422G_MODE_IO_OE  0x01   /* IO als Ausgang */
#define TOCA_EXIO_DI0     (1u << 0)    /* isolierter Digitaleingang 0 */
#define TOCA_EXIO_TP_RST  (1u << 1)    /* Touch-Reset */
#define TOCA_EXIO_LCD_BL  (1u << 2)    /* Hintergrundbeleuchtung (DISP) – nur Ein/Aus */
#define TOCA_EXIO_LCD_RST (1u << 3)    /* LCD-Reset */
#define TOCA_EXIO_SD_CS   (1u << 4)    /* SD-Karte Chip-Select (low aktiv) */
#define TOCA_EXIO_DI1     (1u << 5)    /* isolierter Digitaleingang 1 */

/* ---------- RGB-LCD ST7262, 800x480, RGB565 [WS-GH][WS-DOC] ---------- */
#define TOCA_LCD_H_RES       800
#define TOCA_LCD_V_RES       480
#define TOCA_LCD_PCLK_HZ     (16 * 1000 * 1000)
#define TOCA_LCD_HSYNC_PW    4
#define TOCA_LCD_HSYNC_BP    8
#define TOCA_LCD_HSYNC_FP    8
#define TOCA_LCD_VSYNC_PW    4
#define TOCA_LCD_VSYNC_BP    8
#define TOCA_LCD_VSYNC_FP    8
#define TOCA_LCD_PIN_VSYNC   3
#define TOCA_LCD_PIN_HSYNC   46
#define TOCA_LCD_PIN_DE      5
#define TOCA_LCD_PIN_PCLK    7
#define TOCA_LCD_PIN_DATA    { 14, 38, 18, 17, 10,  39, 0, 45, 48, 47, 21,  1, 2, 42, 41, 40 }
/*                            B3  B4  B5  B6  B7   G2  G3 G4  G5  G6  G7   R3 R4 R5  R6  R7 */

/* ---------- Touch GT911 [WS-GH][WS-DOC] ---------- */
#define TOCA_TOUCH_PIN_INT   4         /* TP_IRQ; wird beim Reset zur Adresswahl genutzt */

/* ---------- CAN / TWAI, Transceiver TJA1051T/3 [WS-GH 07_TWAIreceive][WS-DOC] ---------- */
#define TOCA_CAN_TX          15
#define TOCA_CAN_RX          16

/* ---------- microSD über SPI, CS über CH422G EXIO4 [WS-GH 03_SD_Test][WS-DOC] ---------- */
#define TOCA_SD_MOSI         11
#define TOCA_SD_SCK          12
#define TOCA_SD_MISO         13

/* ---------- RS485 (noch nicht genutzt) [WS-GH 02_RS485_Test][WS-DOC] ---------- */
#define TOCA_RS485_RXD       43
#define TOCA_RS485_TXD       44

/* ---------- USB (USB-Serial-JTAG, Konsole) [WS-DOC] ---------- */
#define TOCA_USB_DN          19
#define TOCA_USB_DP          20
