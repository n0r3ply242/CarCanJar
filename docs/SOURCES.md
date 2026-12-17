# Quellen & Lizenzen

## Eingebunden im Repository
| Komponente | Version | Lizenz | Quelle |
|---|---|---|---|
| LVGL | v9.5.0 (Submodule) | MIT | https://github.com/lvgl/lvgl |
| esp_lcd_touch | 1.2.1 | Apache-2.0 | https://github.com/espressif/esp-bsp (Commit 850ee48) |
| esp_lcd_touch_gt911 | 1.2.2 | Apache-2.0 | dto. |
| Montserrat (Font) | aus LVGL `scripts/built_in_font` | SIL OFL 1.1 | https://github.com/lvgl/lvgl/tree/v9.5.0/scripts/built_in_font |
| Font Awesome Free 5.9.0 (Icons) | aus LVGL `scripts/built_in_font` | CC BY 4.0 (Icons) / OFL (Font) | https://fontawesome.com/license/free |

Übernommene Muster (nicht kopiert, mit Angabe):
- Direct-Mode-Double-Buffer + `on_frame_buf_complete` aus ESP-IDF `examples/peripherals/lcd/rgb_panel` (CC0/Unlicense).
- CH422G-Ansteuerung und GT911-Reset-Sequenz nach Waveshare-Beispielen (Apache-2.0 / Beispiel-Header CC0).

## Werkzeuge (nicht im Firmware-Image)
| Werkzeug | Lizenz | Quelle |
|---|---|---|
| ESP-IDF v5.5.7 | Apache-2.0 | https://github.com/espressif/esp-idf |
| lv_font_conv 1.5.3 | MIT | https://github.com/lvgl/lv_font_conv |
| SDL2 (Simulator) | zlib | https://libsdl.org |

## Hardware-Dokumentation
- Waveshare GitHub: https://github.com/waveshareteam/ESP32-S3-Touch-LCD-4.3B (Apache-2.0, Commit 9e1e8e3)
- Waveshare Wiki: https://docs.waveshare.com/ESP32-S3-Touch-LCD-4.3B

## Geprüfte Projekte (Kompatibilität/Lizenz)
| Projekt | Lizenz | Bewertung |
|---|---|---|
| SavvyCAN – https://github.com/collin80/SavvyCAN | MIT | CSV-Format (GVRET) übernommen; Log-Dateien direkt ladbar |
| ESP32RET – https://github.com/collin80/ESP32RET | MIT | GVRET-Protokoll für Live-Anbindung an SavvyCAN, geplant V0.2 |
| muki01/OBD2_CAN_Bus_Reader, muki01/OBD2_CAN_Bus_Library | **GPL-3.0** | **Kein Code übernommen** (Lizenz würde ganzes Projekt binden). Nur als Ideenquelle. |
| mercedes-benz/odxtools – https://github.com/mercedes-benz/odxtools | MIT | Python, läuft nicht auf ESP32; geplant als PC-Werkzeug zur Aufbereitung von ODX/PDX (V0.4). Keine ODX-Daten im Repo. |
| lv_port_pc_vscode – https://github.com/lvgl/lv_port_pc_vscode | MIT | Vorlage für Simulator-Aufbau; eigener schlanker CMake-Simulator |
| ESP-IDF TWAI | Apache-2.0 | verwendet (Listen-only) |
| SAE J2012 (DTC-Definitionen) | kostenpflichtige Norm | **nicht** eingebunden; Texte dürfen nicht kopiert werden |
| YouTube Data API | Google API-Bedingungen | nicht eingebunden; braucht API-Schlüssel (nie im Repo) |

## Bewusst nicht verwendet
- Mercedes-Logos/Markenzeichen (Markenrecht) – nur Text „Mercedes-Benz“.
- Keine Fahrzeugsignale ohne eigene dokumentierte Messung oder Quelle.

## Projektlizenz
Noch **nicht festgelegt** (Entscheidung Eigentümer). Kompatibel mit allen eingebundenen Teilen wären z. B. MIT oder Apache-2.0.
