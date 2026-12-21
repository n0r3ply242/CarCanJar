## [T1.0.2]

- Gemeinsame Bitratenauswahl für Firmware und Tests. T1.0.1 nutzte bereits eine separate, weniger strenge Erkennung ohne OBD-Voraussetzung.
- Zwei passive Fenster je Bitrate, manuelle Auswahl nur bei fehlerfreier Stille. Keine zweite Diagnosehardware erforderlich.
- Zeitpause, Entscheidungsgrund und Fensterstatistik. App-Update für Windows ab unveränderter T1.0.1 mit lokaler Sicherung.
- Hardware- und Fahrzeugtest stehen aus.

## [T1.0.1]

- Mercedes Universal XXL: 11-/29-Bit OBD, UDS- und KWP-Leseproben über ISO-TP.
- 59 belegte Adresspaare, alle 256 29-Bit-Zielwerte im Plan.
- Hochkant-Fortschritt, Zeitbudget, TX/RX-Anzeige, Live-Frame; Checkpoints und USB-Viewer mit CSV/XML.
- Keine ungeprüften Schreib-/Sessionbefehle. Fahrzeugabnahme offen.

# Changelog

Format: [Keep a Changelog](https://keepachangelog.com/de/1.1.0/), Versionierung: [SemVer](https://semver.org/lang/de/).

## [Unveröffentlicht]

## [T1.0.0] – Testlinie
- Core auf V0.4.0 festgelegt, Universal-Scanner mit passiven Bitratenfenstern, begrenzten OBD-Leseabfragen und referenzbasiertem ID-Vergleich.
- JSON-Berichte mit Prüfsumme, Zwischenständen, explizitem Löschen und USB-Export ohne SD.
- Keine UDS/KWP-Aktivabfragen ohne verifizierte Ziele. Keine M-Freigabe.

## [0.4.0] – Testversion
- P0, P9 · Basis dokumentiert, AGENTS.md aus CLAUDE.md abgeleitet, Gerätetest, Flashanleitung, Abhängigkeiten, Dokumentation und CI-Artefakte aktualisiert.
- P1 · Software-Hochformat und inverse Touchabbildung, größere Schriften und Tasten, Flex-Navigation und Umbruch, Seiten und Tastaturen umgebaut. Headless-Simulator mit Portrait-Bildern und Test aller Displaypunkte.
- P2 · PCF85063A mit Gültigkeitsprüfung, RTC-Rücklesen, SNTP bei erneutem Internetzugang, Berliner Zeit und Zeitquelle im OBD-Bericht.
- P3 · WLAN-Suche mit RSSI, vier lokale NVS-Profile mit Rückleseprüfung, Auswahltasten, Neuverbindung und Vergessen.
- P4, P8 · cc_diag mit deutschen NRC-Texten und DTC-Statusdecoder, Antwortkarte und Rohdaten im Bericht. Direkter Einstieg vom Dashboard. Unbekannte Werte bleiben unbekannt. Tests für vier simulierte Antworten und Fremddaten.
- P5 bis P7 · Keine geschützten Schreibzugriffe oder SRS-Routinen. Fehlende Kilometer- und Codierdaten im Bericht gekennzeichnet.


## [0.3.0]
- W251: bestätigte OBD-II-Abfrage 03, 07, 0A, FIN, MIL und Standbild 0.
- Acht interne TXT-Berichte mit Prüfsumme, über USB am PC exportierbar. Neue Partitionstabelle erfordert vollständiges Image.
- Hardware- und Fahrzeugprüfung ausstehend.

## [0.2.0]
- Fahrzeugauswahl beim Start, Zurück im Menü. Laufende Aufzeichnung vor Wechsel stoppen.
- WLAN (2,4 GHz, WPA2) mit separatem IP- und Internetstatus.
- FAT32-Dateibrowser, FIN-Ordner, CSV, Marker und TXT-Testbericht mit Suchlinks.
- Vor der ersten Aufnahme nach jedem Profilwechsel oder Neustart FIN am Display bestätigen, auch für USB-Aufnahmen.

## [0.1.1]
### Behoben
- ToCa: RGB-Callback in IRAM und Task-Handle in internem DRAM. Verhindert den Registrierungsfehler ESP_ERR_INVALID_ARG beim Displaystart. Hardwaretest ausstehend.
### Hinzugefügt
- GitHub Actions `firmware.yml`: Host-Tests + Firmware-Build (ESP-IDF v5.5.7) bei jedem Push/PR; bei Tag `v*` automatisches Pre-release mit BIN-Dateien und SHA256.
- Flash-Anleitung inkl. Windows: `docs/FLASHING.md`.

## [0.1.0] – 2026-12-17

### Hinzugefügt
- ESP-IDF-Projekt (v5.5.7) für Waveshare ESP32-S3-Touch-LCD-4.3B(-BOX) „ToCa“, 16 MB Flash, 8 MB PSRAM.
- Board-Support `toca_bsp`: I2C, CH422G (Schattenregister), RGB-LCD, GT911-Touch, Backlight, microSD (SPI, CS über EXIO4).
- LVGL 9.5.0 (Submodule) mit eigenem Port: Direct-Mode, 2 PSRAM-Framebuffer, LVGL-Task auf Core 1.
- Schriften Montserrat mit Umlauten + Font-Awesome-Icons (`tools/fonts/gen_fonts.sh`).
- UI: Fahrzeugauswahl, Hauptmenü 3×3, CAN-Sniffer, Signal-Labor, Datenlogger, Einstellungen,
  vorbereitete Seiten Dashboard/Fehlersuche/Steuergeräte/Steuerung/KI-Diagnose/Service.
- Passiver CAN-Empfang `cc_can` (TWAI Listen-only, RX-Task Core 0, Ringpuffer 8192 Frames, Statistik, Busauslastung).
- Datenlogger `cc_storage`: SavvyCAN-GVRET-CSV auf SD, Marker-Datei, keine automatische Formatierung.
- USB-Debug-Konsole `cc_console` (esp_console über USB-Serial-JTAG).
- Plattformunabhängiger Kern `cc_core` (Sniffer-Tabelle, SavvyCAN-Format, Fahrzeugprofile, Signal-Labor-Analyse).
- PC-Simulator (SDL2 / headless Screenshots) und Host-Tests.
- Dokumentation: README, CLAUDE.md, ROADMAP, docs/*.
