# T1.0.2 – Mercedes Universal XXL

Read-only Scanner, 59 Referenzpaare, 256 29-Bit-Zielwerte im Plan, Hochkant-Fortschritt und interner JSON-Export. [Scanablauf](docs/SCAN_PROCEDURE.md), [Teststatus](docs/T1.0.2-TEST.md).

# CarCanJar T1.0.0 · Testlinie

[Versionierung](docs/VERSIONING.md) · [Scanablauf](docs/SCAN_PROCEDURE.md) · [Datenquellen](docs/CAN_DATABASE.md) · [Teststatus](docs/T1.0.0-TEST.md)

Core V0.4.0 (Hochformat). Nur Universal, Sniffer und Einstellungen sichtbar. Noch keine Fahrzeugabnahme.

## V0.4.0 · bisheriger Stand

480 × 800, WLAN-Profile, RTC und Netzwerkzeit. W251 mit bestätigter OBD-Leseabfrage. Keine Steuergeräte-Schreibfunktionen. [Abnahme und offene Phasen](docs/V0.4.0-TEST.md) · [Flashen](docs/FLASHING.md)

## Bisherige Versionen

# CarCanJar

Eigenständiges Fahrzeugdiagnose- und CAN-Analysesystem für Mercedes-Fahrzeuge (W639, W251) und Universal-OBD2
auf dem **Waveshare ESP32-S3-Touch-LCD-4.3B(-BOX)** (Codename **ToCa**).

> **V0.3.0 W251** · [Diagnose und USB-Export](docs/W251.md) · [WLAN und SD](docs/TOCA.md)



![Hauptmenü](docs/screenshots/02_hauptmenue.png)

## Funktionen V0.1.0

| Bereich | Stand |
|---|---|
| Display 800×480 (RGB, ST7262) + Touch (GT911) | ✅ offizielle Waveshare-Initialisierung, LVGL 9.5, tearing-frei (2 Framebuffer) |
| Fahrzeugauswahl (W639, W251, Universal OBD2) | ✅ gespeichert im NVS |
| Hauptmenü 3×3 + alle Menüseiten | ✅ einheitliches Design, nicht unterstützte Funktionen markiert |
| CAN-Empfang (TWAI, Listen-only) | ✅ eigener Task auf Core 0, Ringpuffer im PSRAM |
| CAN-Sniffer | ✅ Verlauf/ID-Tabelle, Std/Ext, DLC, HEX, Zeit, Hz, Busauslastung (Schätzung), Filter, Hervorhebung, Pause, verlorene Frames |
| Signal-Labor | ✅ Referenz-/Ereignisaufnahme + automatische Differenzanalyse |
| microSD + Datenlogger | ✅ SavvyCAN-CSV (GVRET-Format), Ereignismarker, keine Auto-Formatierung |
| USB-Debug-Konsole | ✅ Befehle `info`, `can`, `can_table`, `stream`, `log_start` … |
| PC-Simulator (SDL2) + Host-Tests | ✅ |
| Dashboard, Fehlersuche, Steuergeräte, Steuerung, KI, Service | 🔒 Struktur vorbereitet; aktive Diagnose erst mit Sendefreigabe |

## Firmware herunterladen

Fertige BIN-Dateien: [Releases](https://github.com/n0r3ply242/CarCanJar/releases) · Anleitung: [docs/FLASHING.md](docs/FLASHING.md)

## Schnellstart

```bash
git clone --recursive https://github.com/n0r3ply242/CarCanJar.git
cd CarCanJar
idf.py set-target esp32s3      # ESP-IDF v5.5.x
idf.py build
idf.py -p COM5 flash monitor   # Windows: COMx, Linux: /dev/ttyACM0
```

Simulator: `cmake -B build-sim -S simulator && cmake --build build-sim && ./build-sim/carcanjar_sim`

Details: [docs/DEVELOPMENT.md](docs/DEVELOPMENT.md) · Hardware: [docs/HARDWARE.md](docs/HARDWARE.md) ·
Architektur: [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) · CAN: [docs/CAN.md](docs/CAN.md) · Quellen: [docs/SOURCES.md](docs/SOURCES.md)

## Sicherheitsregeln

- CAN startet passiv. Nur der bestätigte W251-Scan sendet begrenzte OBD-Leseanfragen und ISO-TP-Flusskontrolle.
- Fahrzeugdiagnose und Prüfstandfunktionen sind getrennt; Replay/Steuerung nur später, nur am isolierten Prüfstand.
- Keine erfundenen Hardware- oder Fahrzeugdaten. Simulationsdaten sind gekennzeichnet (`SIM`).
- Keine API-Schlüssel, Zugangsdaten oder privaten Fahrzeugdaten im Repository.

## Lizenz

Projektlizenz noch nicht festgelegt. Eingebundene Fremdsoftware und deren Lizenzen: [docs/SOURCES.md](docs/SOURCES.md).
