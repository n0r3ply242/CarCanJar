## T1.0.1

\`cc_mercedes/mb_xxl\` besitzt Scanplan, Adressdaten und parser. CAN-Treiber arbeitet exklusiv im Scanner-Task; UI liest eine gesperrte Momentaufnahme. Gemeinsame LVGL-Fortschrittsansicht für Simulator und Firmware. Hardwarebasis unverändert.

# Architektur

```
main/            app_main, HAL-Implementierung ESP (NVS-Settings)
components/
  toca_bsp/      Hardware: I2C, CH422G, RGB-LCD, GT911, SD (Pins: toca_pins.h)
  cc_lvgl_port/  LVGL 9.5 Port: Direct-Mode, 2 Framebuffer PSRAM, Tick, Touch
  cc_can/        TWAI Listen-only, RX-Task, Ringpuffer, Statistik, Sniffer-Tabelle
  cc_storage/    SD-Mount, CSV-Logger-Task (SavvyCAN), Marker
  cc_console/    USB-Serial-JTAG REPL (esp_console)
  cc_core/       plattformunabhängig: Typen, Sniffer-Tabelle, SavvyCAN-Format,
                 Signal-Labor, Fahrzeugprofile, HAL-Interface cc_hal.h
  cc_ui/         LVGL-UI (Firmware + Simulator), Seiten src/page_*.c, Fonts
  lvgl/          Submodule v9.5.0
  esp_lcd_touch*/ aus espressif/esp-bsp (Apache-2.0)
simulator/       PC-Simulator (SDL2 oder Headless-Screenshots) + HAL-Simulation
tests/           Host-Tests für cc_core
```

## Schichten
UI (`cc_ui`) spricht nur `cc_hal.h` an. Firmware (`main/cc_hal_esp.c` + Komponenten) und Simulator (`simulator/cc_hal_sim.c`) implementieren dieselbe Schnittstelle. `cc_hal_is_simulation()` steuert das „SIM“-Badge.

## Tasks (Firmware)
| Task | Core | Prio | Zweck |
|---|---|---|---|
| CAN-RX | 0 | max−3 | Frames aus TWAI → Ringpuffer |
| Logger | 0 | 5 | Ringpuffer → SD, fsync alle 2 s |
| LVGL | 1 | 2 | Rendering, Touch |
| Konsole | – | Standard | USB-REPL, optional Stream |

## Fahrzeugprofile
`cc_core/src/cc_vehicle.c`: W639 (2012/13), W251 (2008), Universal OBD2. Jedes Profil hat Startbitrate und eine Signalliste, die in V0.1.0 **leer** ist (keine verifizierten Signale). Neue Profile = neuer Eintrag in der Tabelle; Menüstruktur bleibt identisch.

## Design
Farben BG #090909, Fläche #171717, Akzent #DC2626, Text #FFFFFF, Graustufen – **kein Blau**. 800×480, Touchziele ≥ 56 px, Header 64 px. Schrift Montserrat (OFL), Icons Font Awesome Free 5.9.0 (CC BY 4.0), erzeugt mit `tools/fonts/gen_fonts.sh`.

## 1.x
Core und Diagnosedaten: siehe [VERSIONING.md](VERSIONING.md). Neuer report/parser-Kern in cc_mercedes, exklusiver Scan-Worker in cc_can.
