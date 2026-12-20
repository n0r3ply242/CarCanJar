# Schnittstellen und Datenformate

## Passiver CAN-Empfang

TWAI übergibt die Rahmen über 512 Warteschlangenplätze an den Empfang auf Kern 0. Der PSRAM-Ringpuffer hält 8192 Einträge. Jeder Leser zählt übersprungene Einträge unabhängig. `components/cc_can/include/cc_can.h:1–29` `components/cc_can/cc_can.c:13–16` `components/cc_can/cc_can.c:266–304`

| Feld in `cc_frame_t` | Typ | Bedeutung nach `components/cc_core/include/cc_can_types.h:15–24` |
|---|---|---|
| `ts_us` | `uint64_t` | Mikrosekunden seit System- oder Aufzeichnungsstart |
| `id` | `uint32_t` | Kennung mit 11 oder 29 Bit |
| `dlc` | `uint8_t` | Nutzlänge von 0 bis 8 |
| `flags` | `uint8_t` | `0x01` erweiterte Kennung, `0x02` Anforderungsrahmen |
| `data` | `uint8_t[8]` | Datenfeld |

## Aktive Abfrage und ISO-TP

Die W251-Sitzung ersetzt den passiven Treiber vorübergehend. Sie verwendet 500 kbit/s, 64 Empfangsplätze und keine Sendewarteschlange. Anfrage an `0x7DF`, Antworten von `0x7E8` bis `0x7EF` mit 11 Bit. Erweiterte Kennungen und Anforderungsrahmen scheiden aus. `components/cc_can/diagnosis.inc:37–51` `components/cc_can/diagnosis.inc:69–111`

- Einzelrahmen liefern die Antwort unmittelbar. Ein erster Mehrfachrahmen nennt die Gesamtlänge. Je Abfrage und Antwortkennung stehen 512 Byte bereit. Folgerahmen müssen die erwartete Sequenznummer tragen. `components/cc_core/src/obd.c:24–67` `components/cc_core/include/obd.h:6–15`
- Für die Flusskontrolle verwendet der Sender die Antwortkennung abzüglich acht und die ersten Bytes `30 00 05` in Hexadezimalschreibweise. Er wartet höchstens 100 ms auf die Sendemeldung. `components/cc_can/diagnosis.inc:37–52`
- Die Frist ab Abfragebeginn beträgt zunächst 550 ms, bei Mehrfachrahmen mindestens 1800 ms und bei ausstehender Antwort 5000 ms. `components/cc_can/diagnosis.inc:54–90`

### Dienste und Grenzen

| Modus in Hexadezimalschreibweise | Abfrage nach `components/cc_core/src/obd.c:11–22` und `components/cc_core/src/obd.c:181–210` |
|---|---|
| 03, 07, 0A | Gespeicherte, vorläufige und dauerhafte Fehler |
| 09, PID 02 | Fahrzeugidentifikation |
| 01, PID 01 | Kontrollleuchte und gemeldete Fehleranzahl |
| 02, PID 02 | Auslösender Fehler für Standbild 0 |
| 02, PID 05, 0C, 0D | Kühlmitteltemperatur, Drehzahl und Geschwindigkeit für Standbild 0 |

Die letzten drei Werte werden nur bei einem gemeldeten Auslöser angefragt. `components/cc_can/diagnosis.inc:54–64`

UDS- und KWP2000-Sitzungen, automatische Adresssuche und geschützter Zugang fehlen. Es gibt keinen Schlüsselaustausch und keine Codiersicherungen mit eigener Aufbewahrungsfrist. `docs/V0.4.0-TEST.md:8–11` `components/cc_core/src/obd.c:172`

### Negative Antworten

| NRC | Meldung nach `components/cc_diag/cc_diag.c:3–17` |
|---|---|
| 0x10 | Allgemeine Ablehnung |
| 0x11 | Dienst nicht unterstützt |
| 0x12 | Unterfunktion nicht unterstützt |
| 0x13 | Nachrichtenformat oder Länge ungültig |
| 0x21 | Steuergerät beschäftigt |
| 0x22 | Bedingungen nicht erfüllt |
| 0x24 | Reihenfolge ungültig |
| 0x31 | Anfrage außerhalb des gültigen Bereichs |
| 0x33 | Zugriff verweigert |
| 0x78 | Antwort steht aus |

## Interner Bericht

Der Platz mit Index `(id-1) % 8` umfasst 1 MiB. Der Kopf besteht aus vier Werten vom Typ `uint32_t`. Die Liste ordnet die Nummern absteigend. `components/cc_can/reports.c:9–44`

| Feld | Inhalt | Beleg |
|---|---|---|
| `magic` | Kennwert `0x334A4343` | `components/cc_can/reports.c:9–27` |
| `id` | Berichtsnummer größer null | `components/cc_can/reports.c:20–44` |
| `bytes` | Textlänge größer null und kleiner als Platzgröße abzüglich Kopf | `components/cc_can/reports.c:20–27` |
| `crc` | CRC32 über die Textbytes | `components/cc_can/reports.c:47–100` |

### Text in Ausgabereihenfolge

| Abschnitt | Felder und Bedingungen | Beleg |
|---|---|---|
| Anfang | Profil und laufende Nummer, Version, Profil, Protokoll, Kennungsbreite, Bitrate | `components/cc_can/reports.c:66–82` `components/cc_core/src/obd.c:157` |
| Zeit | Datum, Uhrzeit, Quelle und Berlin oder Platzhalter | `components/cc_core/src/obd.c:158–162` `main/cc_hal_esp.c:130–138` |
| Karte | Kennung bei gültiger Antwort oder NRC, Funktion unbekannt | `components/cc_core/src/obd.c:163–171` |
| Grenzen | Kilometerstände unbekannt, Codiersicherungen nicht verfügbar | `components/cc_core/src/obd.c:172` |
| Zusammenfassung | Ggf. Abbruchgrund, Warnung bei fehlendem Modus 03, gültige Antworten und Anzahl der Code-Einträge | `components/cc_core/src/obd.c:173–176` |
| Antwort | Kennung, Abfragename und Modus, ggf. NRC mit Text, fehlende Antwort oder Ist- und Soll-Länge mit bis zu 32 Rohbytes | `components/cc_core/src/obd.c:177–190` |
| Fehlergruppe | Anzahl, Fehlercode, zwei Rohbytes, Hinweis und Suchverweis pro Eintrag | `components/cc_core/src/obd.c:191–199` |
| Fahrzeug und Kontrollleuchte | Identifikation, Leuchtenzustand, Anzahl und vier Rohbytes | `components/cc_core/src/obd.c:199–203` |
| Standbild | Auslöser, Temperatur in °C, Drehzahl in U/min, Geschwindigkeit in km/h | `components/cc_core/src/obd.c:203–210` |
| Abschluss | Geltungsbereich, mögliche Mehrfachnennung und Grenzen der Hinweise | `components/cc_core/src/obd.c:211–212` |

### Prüfsumme und Rücklesen

`esp_rom_crc32_le(0, …)` berechnet die Prüfsumme. Der Export beginnt mit `0xFFFFFFFF`, verarbeitet die Bits mit `0xEDB88320` und verknüpft das Ergebnis abschließend per XOR mit `0xFFFFFFFF`. Für den Vergleich zählen die ursprünglichen Bytes einschließlich Zeilenenden. `components/cc_can/reports.c:47–100` `tools/ToCa-Export.html:29–39`

## USB-Konsole

| Befehl | Wirkung nach `components/cc_console/cc_console.c:153–164` |
|---|---|
| `info`, `can`, `can_table` | Systemdaten, CAN-Statistik, Nachrichtentabelle |
| `can_start <bit/s>`, `can_stop` | Passiven Empfang starten oder stoppen |
| `stream on`, `stream off` | Laufende Rahmenausgabe umschalten |
| `sd`, `ls` | Karteninformationen oder Aufzeichnungsliste |
| `log_start`, `log_stop`, `marker <Text>` | Aufzeichnung steuern und Ereignis markieren |
| `reports` | Interne Berichte abfragen |

### Übertragung bei 115200 Bit/s

Bei laufender Diagnose folgt `@BUSY`. Sonst endet die laufende Rahmenausgabe. Ein nicht ladbarer Bericht ergibt `@ERROR`. `docs/W251.md:24–26` `components/cc_console/reports.inc:1–18`

1. `reports` liefert `@LIST` gefolgt von Nummern und `END`. `components/cc_console/reports.inc:6–13`
2. `reports <Nummer>` gibt lesbaren Text ohne Wagenrücklauf aus. `components/cc_console/reports.inc:14–21`
3. `reports <Nummer> hex` liefert `@REPORT <Nummer> <Bytezahl> <CRC32>` mit achtstelliger hexadezimaler Prüfsumme. Jede Zeile `@D` enthält bis zu 64 Byte als Hexadezimalpaare. `@DONE` beendet die Folge. `components/cc_console/reports.inc:22–38`

## SD-Karte und CSV

Ordner folgen `<PROFIL>_<FIN>` in Großbuchstaben. Die nächste Nummer liegt um eins über der größten gefundenen Nummer und hat mindestens vier Stellen. `components/cc_core/src/cc_vehicle.c:66–83` `components/cc_storage/cc_storage.c:90–123` `components/cc_storage/cc_storage.c:175–190`

| Datei | Inhalt | Beleg |
|---|---|---|
| `can_%04d.csv` | Empfangene CAN-Rahmen im SavvyCAN-Format | `components/cc_storage/cc_storage.c:128–190` `docs/SOURCES.md:30` |
| `can_%04d_marker.csv` | Mikrosekunden seit Beginn, Bezeichnung und laufende Nummer | `components/cc_storage/cc_storage.c:268–285` |
| `can_%04d.txt` | Version, Baureihe, Fahrzeugidentifikation, Dateiname, Dauer, Rahmen, Verluste, Markierungen, Schreibstatus und Suchverweise | `components/cc_storage/cc_storage.c:225–245` |

`Time Stamp,ID,Extended,Dir,Bus,LEN,D1,D2,D3,D4,D5,D6,D7,D8` ist die Kopfzeile. Es folgen Mikrosekunden, achtstellige Hex-Kennung, `true` oder `false`, `Rx`, Busnummer, Länge und acht Hex-Bytes. Fehlende Bytes erscheinen als `00`. Ein Komma folgt auch dem letzten Datenbyte. `components/cc_core/include/cc_savvycan.h:15` `components/cc_core/src/cc_savvycan.c:5–24`

## Partitionen und Einstellungen

| Name | Beginn | Größe in Byte nach `partitions.csv:1–6` |
|---|---|---|
| `nvs` | `0x9000` | `0x6000` |
| `phy_init` | `0xF000` | `0x1000` |
| `factory` | `0x10000` | `0x700000` |
| `reports` | `0x710000` | `0x800000` |

Der NVS-Bereich `carcanjar` enthält `vehicle` (Profil), `bitrate` (Bit/s), `backlight` (Beleuchtung), `debug` (Protokollierung) und `usbstream` (Rahmenausgabe). `main/cc_hal_esp.c:19` `main/cc_hal_esp.c:148–183`

`toca_net` speichert unter `profiles` bis zu vier WLAN-Profile als gemeinsamen Datenblock. `components/cc_ui/src/network.c:14–42` `docs/V0.4.0-TEST.md:7`
