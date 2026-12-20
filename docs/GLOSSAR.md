# Glossar

## Projektbegriffe

| Begriff | Bedeutung im Projekt | Beleg |
|---|---|---|
| ToCa | Gerät mit ESP32-S3, Anzeige und Berührungseingabe | `docs/W251.md:11` `docs/HARDWARE.md:3` |
| Fahrzeugprofil | Auswahl einer Baureihe oder des allgemeinen OBD-Profils ohne Nachweis des Fahrzeugprotokolls | `components/cc_core/src/cc_vehicle.c:10–53` `docs/W251.md:11` |
| FIN | Fahrzeug-Identifizierungsnummer mit 17 Zeichen für die Ordnerzuordnung | `components/cc_core/src/cc_vehicle.c:10–83` |
| Antwortkarte | Liste der beobachteten Antwortkennungen mit gültiger Antwort oder NRC | `components/cc_core/src/obd.c:163–171` |
| ADR | Nummerierter Eintrag im [Entscheidungsprotokoll](ENTSCHEIDUNGEN.md) | [Leseregel](ENTSCHEIDUNGEN.md#leseregel) |

## CAN und Diagnose

| Begriff | Bedeutung | Beleg |
|---|---|---|
| CAN und TWAI | Fahrzeugbus und zugehörige Schnittstelle des ESP32-S3 | `components/cc_can/include/cc_can.h:1–12` `components/cc_can/cc_can.c:146–193` |
| Ringpuffer | Umlaufender Speicher mit eigenem Lesestand je Verbraucher | `components/cc_can/cc_can.c:266–304` |
| OBD | Hier die abgasbezogene Fahrzeugdiagnose | `docs/W251.md:11` |
| ISO-TP | Verfahren zum Zusammensetzen einer Antwort aus mehreren CAN-Rahmen | `components/cc_core/src/obd.c:24–67` |
| PID | Kennung eines abgefragten Parameters innerhalb eines Dienstes | `components/cc_core/src/obd.c:11–22` `docs/W251.md:20` |
| NRC | Ablehnungsgrund oder Meldung über eine noch ausstehende Antwort | `components/cc_diag/cc_diag.c:3–17` |
| UDS und KWP2000 | Diagnoseprotokolle ohne eigene Sitzungen in 0.4.0 | `docs/V0.4.0-TEST.md:8` |

## Speicher und Abkürzungen

| Begriff | Bedeutung | Beleg |
|---|---|---|
| PSRAM | Arbeitsspeicher für Bilddaten und CAN-Ringpuffer | `docs/HARDWARE.md:3` `components/cc_can/cc_can.c:52–60` |
| NVS | Dauerhafte Ablage benannter Einstellungen | `main/cc_hal_esp.c:148–183` |
| RTC | Echtzeituhr für die Zeit ohne Netzabgleich | `docs/V0.4.0-TEST.md:6` `docs/V0.4.0-TEST.md:19–20` |
| CRC32 | 32-Bit-Prüfsumme über die Berichtsbytes | `components/cc_can/reports.c:75–100` |
