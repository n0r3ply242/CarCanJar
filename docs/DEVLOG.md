## [T1.0.2]

- Gemeinsame Bitratenauswahl für Firmware und Tests. T1.0.1 nutzte bereits eine separate, weniger strenge Erkennung ohne OBD-Voraussetzung.
- Zwei passive Fenster je Bitrate, manuelle Auswahl nur bei fehlerfreier Stille. Keine zweite Diagnosehardware erforderlich.
- Zeitpause, Entscheidungsgrund und Fensterstatistik. App-Update für Windows ab unveränderter T1.0.1 mit lokaler Sicherung.
- Hardware- und Fahrzeugtest stehen aus.

# T1.0.1

XXL-Plan, Protokollparser, Hochkant-Progress, Berichtsformat v2 und lokale USB-Auswertung.

# ToCa 0.4.0

Hochformat, Zeit, WLAN, bessere OBD-Auswertung und Simulatorlauf. Umfang und ausstehende Hardwaretests siehe Abnahme.

[Abnahme](V0.4.0-TEST.md)

# Entwicklungsprotokoll

## 2026-12-17 – V0.1.0
- Repo enthielt nur README. Struktur aufgebaut (ESP-IDF-Projekt, Komponenten, Simulator, Tests, Doku).
- Versionen festgelegt: ESP-IDF v5.5.7, LVGL v9.5.0 (gleiche LVGL-Version wie ESP-IDF-5.5-Beispiel `rgb_panel`).
- Pins aus Waveshare-GitHub + Wiki übernommen, Quelle je Block in `toca_pins.h`.
- GT911-Treiber aus esp-bsp eingebunden (offline baubar, keine Registry nötig).
- Eigener LVGL-Port statt `esp_lvgl_adapter`: weniger Abhängigkeiten, Registry in der Build-Umgebung nicht erreichbar.
- CAN: Listen-only fest verdrahtet, Ringpuffer, Sniffer, Busauslastung (Schätzung), verlorene Frames.
- Logger: SavvyCAN-CSV, gegen SavvyCAN-Quellcode geprüft. Marker in Zusatzdatei. Keine Formatierung.
- Signal-Labor: Referenz/Ereignis/Differenz; Host-Test mit simulierten Daten (2 Ereignis-Bytes gefunden, 11 Rausch-Bytes ausgeblendet).
- UI nach Design-Screenshots des Eigentümers; Screenshots im Simulator geprüft (`docs/screenshots/`).
- Build: `idf.py build` OK, App ≈ 925 KB (87 % Partition frei). Host-Tests bestanden.

### Offen
- **Test auf echter Hardware** (Display-Timing, Touch, SD, CAN am Fahrzeug).
- RTC-Treiber (PCF85063A), Uhrzeit im Header zeigt bis dahin `--:--`.
- Bordspannungsmessung: kein dokumentierter Messpfad.
- Dimmen der Hintergrundbeleuchtung laut Waveshare nicht möglich (nur Ein/Aus).
- Fahrzeugspezifische Bitraten/Signale W639/W251: nicht verifiziert.
- Projektlizenz: Entscheidung Eigentümer.

## 2026-12-17 – Release-Prozess
- Release v0.1.0 als Pre-release (nicht auf Hardware getestet), Komplettimage an 0x0.
- CI: `.github/workflows/firmware.yml` nutzt Docker-Image `espressif/idf:v5.5.7` über `espressif/esp-idf-ci-action@v1.2.0`. Tag muss zu `CC_FW_VERSION` passen.
- Neues Release: Version in `cc_version.h` + CHANGELOG erhöhen, mergen, Tag `vX.Y.Z` pushen.

## 2026-12-21 · T1.0.0
Basis feature/toca-0.4.0; main unverändert. Scan und Berichte getrennt erweitert; Hosttests lokal grün, Fahrzeugtests ausstehend.
