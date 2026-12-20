# Architektur des ToCa

## Schichten und Datenwege

Die Pfeile zeigen Datenflüsse im passiven Betrieb und während einer bestätigten Sitzung. `main/main.c:24–69` `components/cc_can/cc_can.c:117–143` `components/cc_can/diagnosis.inc:54–125` `components/cc_can/reports.c:66–100` `components/cc_console/reports.inc:1–41`

```mermaid
flowchart BT
  T["TWAI"] -->|passiv| Q["Empfangswarteschlange"]
  Q --> R["Ringpuffer im PSRAM"]
  R --> A["Aufzeichnung auf SD-Karte"]
  R --> U["USB-Konsole"]
  T -->|aktive Sitzung| D["OBD-Auswertung"]
  D --> F["Berichte im Flash"]
  F --> U
  F --> O["Oberfläche"]
  H["Geräteabstraktion"] --> O
  V["Fahrzeugprofil"] --> O
  O --> B["Bildausgabe"]
```

Aufzeichnung, USB-Ausgabe und Darstellung greifen auf unterschiedliche Ansichten der Daten zu. `components/cc_storage/cc_storage.c:128–154` `components/cc_console/cc_console.c:1–65` `components/cc_core/include/cc_hal.h:81–100` `components/cc_ui/src/page_scan.c:37–58` `components/cc_core/src/cc_vehicle.c:10–53`

## Arbeitsteilung

Kern 0 empfängt mit Priorität `configMAX_PRIORITIES - 3`. Auf Kern 1 arbeitet LVGL mit Priorität 2. So hat die Bildaufbereitung einen eigenen Kern und geringere Priorität. Für die genaue Nummerierung der Kerne gilt „Grund nicht belegt“. `components/cc_can/cc_can.c:13–16` `components/cc_lvgl_port/cc_lvgl_port.c:13–19`

Die Warteschlange vor dem Empfang fasst 512 Nachrichten. Ein Schreiber legt die Rahmen im PSRAM ab und veröffentlicht erst dann den Schreibstand atomar. `components/cc_can/cc_can.c:13–16` `components/cc_can/cc_can.c:52–86` `components/cc_can/cc_can.c:146–193`

Jeder Leser beginnt am aktuellen Stand und führt einen eigenen Zähler. Nach 8192 Rahmen überschreibt der Schreiber alte Daten. Der Leser prüft nach dem Kopieren erneut auf Überholung. Ein langsamer Leser kann somit Daten verlieren. `components/cc_can/include/cc_can.h:24–29` `components/cc_can/cc_can.c:266–304`

## Bildschirm und Speicher

Zwei native Framebuffer im PSRAM versorgen die RGB-Anzeige mit 800 × 480 Bildpunkten. Ein zusätzlicher Zeichenpuffer für 480 × 800 Bildpunkte in RGB565 belegt 768000 Byte. Die Software dreht die Ausgabe und rechnet Berührungen des GT911 umgekehrt um. `docs/HARDWARE.md:3` `components/toca_bsp/src/toca_bsp.c:85–123` `components/cc_lvgl_port/cc_lvgl_port.c:46–81` `components/cc_lvgl_port/cc_lvgl_port.c:116–164`

Die Rückruffunktion `on_fb_complete` liegt im IRAM, die Referenz `s_task` im DRAM. Das behebt den früheren Registrierungsfehler beim Start. `components/cc_lvgl_port/cc_lvgl_port.c:22–36` `CHANGELOG.md:27–29`

Die Partition `reports` reserviert 8 MiB unabhängig von der SD-Karte. Acht Plätze zu je 1 MiB begrenzen die Aufbewahrung. `partitions.csv:6` `components/cc_can/reports.c:9–44`

## Grenzen der Abstraktion

`cc_hal` vereinheitlicht Uhrzeit, Einstellungen, CAN und Aufzeichnung für Gerät und Simulation. `cc_vehicle` ordnet Profile und Ordnernamen zu. Die WLAN-Verwaltung der Oberfläche verwendet NVS direkt. `components/cc_core/include/cc_hal.h:4–6` `components/cc_core/include/cc_hal.h:63–100` `components/cc_core/src/cc_vehicle.c:10–83` `components/cc_ui/src/network.c:26–40`

Der Simulator erzeugt eigene Daten. Er belegt weder die Reaktionszeit des Bildschirms noch das Verhalten des CAN-Busses am Fahrzeug. `simulator/cc_hal_sim.c:43–103` `docs/V0.4.0-TEST.md:5–8`

## Gestaltung

| Element | Vorgabe oder Umsetzung | Beleg |
|---|---|---|
| Farben | Hintergrund `#090909`, Text `#FFFFFF`, Akzent `#DC2626`, Grün für Status, Bernstein für Hinweise | `components/cc_ui/src/cc_ui_priv.h:10–20` |
| Schrift | Grundschrift 28, Ersatzschrift 24, Uhr 32 und Status 24 Bildpunkte | `components/cc_ui/src/cc_ui.c:62–64` `components/cc_ui/src/cc_ui.c:138–139` |
| Aufbau | Kopfbereich 128 Bildpunkte, Inhalte in Spalten, Text mit Umbruch | `components/cc_ui/src/cc_ui_priv.h:29–31` `components/cc_ui/src/cc_widgets.c:10–30` |
| Schaltflächen | Gemeinsame Vorlage mit voller Breite und mindestens 72 Bildpunkten Höhe | `components/cc_ui/src/cc_widgets.c:41–59` |

Lesbarkeit, Verschieben langer Inhalte und Überlagerungen bleiben am Gerät zu prüfen. `docs/V0.4.0-TEST.md:16–18`
