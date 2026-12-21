# ToCa 0.4.0

Physisch RGB 800 × 480, logisch 480 × 800. Zwei native Panelpuffer und ein zusätzlicher RGB565-Zeichenpuffer mit 768000 Byte im PSRAM. GT911 wird invers abgebildet. PCF85063A über I²C an 0x51 in UTC. Pufferbatterie prüfen.

[Abnahme](V0.4.0-TEST.md)

# Hardware – ToCa

**Waveshare ESP32-S3-Touch-LCD-4.3B(-BOX)**, ESP32-S3 (N16R8: 16 MB Flash, 8 MB Octal-PSRAM), 4,3" 800×480 RGB-LCD, GT911-Touch, CAN, RS485, microSD.

Quellen:
- [WS-GH] https://github.com/waveshareteam/ESP32-S3-Touch-LCD-4.3B (geprüft: Commit 9e1e8e3)
- [WS-DOC] https://docs.waveshare.com/ESP32-S3-Touch-LCD-4.3B

Alle Pins stehen zentral in `components/toca_bsp/include/toca_pins.h` (mit Quelle je Block).

## Pinbelegung

| Funktion | GPIO / Leitung | Quelle |
|---|---|---|
| I2C SDA / SCL (CH422G, GT911, RTC) | 8 / 9, 400 kHz | WS-GH `09_lvgl_v9_demo`, WS-DOC |
| LCD VSYNC / HSYNC / DE / PCLK | 3 / 46 / 5 / 7 | WS-GH `waveshare_rgb_lcd_port.h` |
| LCD Daten B3–B7 | 14, 38, 18, 17, 10 | dto. |
| LCD Daten G2–G7 | 39, 0, 45, 48, 47, 21 | dto. |
| LCD Daten R3–R7 | 1, 2, 42, 41, 40 | dto. |
| LCD Timing | PCLK 16 MHz, H/V: PW 4, BP 8, FP 8 | dto. |
| Touch INT | 4 | dto. |
| CAN TX / RX (TJA1051T/3) | 15 / 16 | WS-GH `07_TWAIreceive`, WS-DOC |
| microSD MOSI / SCK / MISO | 11 / 12 / 13 | WS-GH `03_SD_Test` |
| RS485 RX / TX | 43 / 44 | WS-DOC |
| USB D− / D+ | 19 / 20 | WS-DOC |

### CH422G I/O-Expander (I2C 0x24 Modus, 0x38 Ausgänge) – Quelle WS-GH `05_IO_Test/lib/CH422G/CH422G.h`

| EXIO | Funktion |
|---|---|
| 0 | DI0 (isolierter Eingang) |
| 1 | TP_RST (Touch-Reset) |
| 2 | LCD_BL (Hintergrundbeleuchtung) |
| 3 | LCD_RST |
| 4 | SD_CS (low aktiv) |
| 5 | DI1 (isolierter Eingang) |

## Bekannte Einschränkungen / offene Punkte

| Thema | Stand | Quelle / Status |
|---|---|---|
| Helligkeit dimmen | Laut Waveshare nur **Ein/Aus** über EXIO2 | WS-DOC; Firmware bietet nur Schalter |
| CAN-Abschlusswiderstand 120 Ω | Per DIP-Schalter, ab Werk **aus** | WS-DOC; im Fahrzeug aus lassen (Bus ist terminiert) |
| RTC PCF85063A | auf I2C vorhanden, Treiber fehlt noch | geplant V0.2 |
| Bordspannung messen | **kein dokumentierter Messpfad** gefunden | offen – nicht implementiert |
| Unterschied 4.3B vs. 4.3B-BOX | keine abweichende Pinbelegung dokumentiert | Gehäusevariante; auf Gerät verifizieren |
| ESP-IDF | Waveshare validiert v5.5.2; CarCanJar nutzt v5.5.7 (gleicher Minor) | WS-DOC |

**Noch nicht auf echter Hardware getestet** (Stand V0.1.0, Build nur in der Cloud-Sandbox).
