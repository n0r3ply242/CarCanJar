# CLAUDE.md – Arbeitsregeln für KI-Assistenten in diesem Repository

## Projekt
CarCanJar: Fahrzeugdiagnose/CAN-Analyse auf Waveshare ESP32-S3-Touch-LCD-4.3B(-BOX) („ToCa“). Sprache der UI und Doku: Deutsch.

## Verbindliche Regeln
- **Keine erfundenen Hardware- oder Fahrzeugdaten.** Jede Pin-/Signalangabe braucht eine Quelle (docs/SOURCES.md) oder eigene, dokumentierte Messung.
- **CAN startet passiv. Aktive W251-Leseabfrage nur nach Bestätigung.** Keine Sendefunktion ohne ausdrückliche Freigabe des Eigentümers. Keine unkontrollierten Sendebefehle.
- Fahrzeugdiagnose und Prüfstandfunktionen getrennt halten. Die KI darf nie eigenständig CAN-Befehle ausführen.
- Simulationsdaten kennzeichnen (`cc_hal_is_simulation()` → Badge „SIM“).
- **Niemals Blau** in der UI. Farben: BG #090909, Fläche #171717, Akzent #DC2626, Text #FFFFFF, Graustufen.
- SD-Karte nie automatisch formatieren. Keine Sicherung der Originalfirmware nötig.
- Keine API-Schlüssel, Zugangsdaten, VINs oder private Fahrzeugdaten committen.
- Lizenzen beachten: GPL-Code (z. B. muki01/OBD2_*) nicht kopieren; MIT/Apache/CC0 mit Quellenangabe.

## Struktur
- `components/toca_bsp` Hardware (Pins in `toca_pins.h` mit Quellen)
- `components/cc_core` plattformunabhängige Logik (auch im Simulator/Tests)
- `components/cc_ui` LVGL-UI (Firmware + Simulator), Seiten in `src/page_*.c`
- `components/cc_can`, `cc_storage`, `cc_console`, `cc_lvgl_port` Firmware-Module
- `main/` Einstieg + HAL (`cc_hal.h`-Implementierung), `simulator/` PC-Simulator + HAL
- Doku in `docs/`, fortlaufendes Entwicklungsprotokoll `docs/DEVLOG.md`

## Arbeitsweise
- Nach Änderungen: `idf.py build` und Simulator/Tests (`docs/DEVELOPMENT.md`).
- UI-Änderungen mit `carcanjar_sim --screenshots` prüfen und Screenshots in `docs/screenshots/` aktualisieren.
- CHANGELOG.md und docs/DEVLOG.md pflegen; Versionsnummer in `components/cc_core/include/cc_version.h`.

## M/T ab 1.x
[Versionierung und Freigabe](docs/VERSIONING.md), [Scanner](docs/SCAN_PROCEDURE.md). T nie automatisch nach M mergen.
