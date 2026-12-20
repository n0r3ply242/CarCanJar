# Entscheidungen für ToCa 0.4.0

## Leseregel

Das Datum bezeichnet den dokumentierten Bezugsstand vom 20.12.2026, kein rekonstruiertes Beschlussdatum. Der Abgleich gilt für Commit `3b107c238`. `docs/V0.4.0-BASIS.md:3` `CHANGELOG.md:7–13`

Die Titel benennen Prüffragen. Bei fehlender Umsetzung belegt die letzte Spalte den Funktionsumfang. Daraus folgt kein Beschluss für eine spätere Version. `docs/V0.4.0-TEST.md:5–13`

## A Aufbau und Betrieb

| Kennung und Titel | Datum | Kontext | Zwänge | Entscheidung | Konsequenzen | Belegstellen |
|---|---|---|---|---|---|---|
| **ADR-0001** Passiver Start | 20.12.2026 | Busbeobachtung | Senden nur nach Freigabe | TWAI startet im reinen Empfang | Keine Diagnoseanfrage beim Start | `docs/CAN.md:3` `components/cc_can/cc_can.c:146–193` |
| **ADR-0002** Startfehler der Anzeige | 20.12.2026 | Registrierung schlägt fehl | ESP_ERR_INVALID_ARG | Rückruf in IRAM, Aufgabenreferenz in DRAM | Fehler beim Bildschirmstart behoben, Geräteprüfung offen | `CHANGELOG.md:26–29` `components/cc_lvgl_port/cc_lvgl_port.c:22–36` |
| **ADR-0003** Zwei Framebuffer | 20.12.2026 | RGB-Ausgabe | Zusätzlicher Zeichenpuffer | Zwei native Puffer im PSRAM. Grund nicht belegt | Speicherbedarf zusätzlich zur Zeichenfläche | `docs/HARDWARE.md:3` `components/cc_lvgl_port/cc_lvgl_port.c:116–147` |
| **ADR-0004** Eigene LVGL-Anbindung | 20.12.2026 | Bildausgabe | Paketquelle nicht erreichbar | Eigene Anbindung statt esp_lvgl_adapter | Weniger Abhängigkeiten | `docs/DEVLOG.md:11–14` |
| **ADR-0005** Berichte im Flash | 20.12.2026 | Betrieb ohne Karte | Ergebnis nach Neustart benötigt | Eigene Partition | Abruf über USB möglich | `docs/V0.4.0-TEST.md:21–23` `partitions.csv:6` `components/cc_console/reports.inc:1–21` |
| **ADR-0006** Acht Plätze | 20.12.2026 | Fortlaufende Berichte | 8 MiB reserviert | Platz zyklisch aus Nummer bestimmen. Grund nicht belegt | Ältester Bericht weicht, vorher sichern | `docs/W251.md:24` `components/cc_can/reports.c:9–44` |
| **ADR-0007** Prüfung vor dem Fahrzeugversuch | 20.12.2026 | Rechnerprüfungen und Simulation | Gerätenachweis fehlt | Rechnerprüfungen automatisiert, OBD-Simulator vor Fahrzeugversuch vorgesehen | Keine erzwungene Reihenfolge für alle Geräteprüfungen nachgewiesen | `.github/workflows/firmware.yml:15–55` `docs/W251.md:14` `docs/V0.4.0-TEST.md:21–24` |
| **ADR-0008** Fahrzeugordner | 20.12.2026 | Aufzeichnungen mehrerer Fahrzeuge | Profil und Identifikation erforderlich | Baureihenschlüssel und FIN mit Unterstrich verbinden. Grund nicht belegt | Dateien je Fahrzeug getrennt | `components/cc_core/src/cc_vehicle.c:66–83` `components/cc_storage/cc_storage.c:90–104` |
| **ADR-0009** FIN prüfen | 20.12.2026 | Ordnerbildung | 17 Zeichen | Ziffern und Buchstaben außer I, O, Q zulassen. Grund nicht belegt | Ungültige Eingabe verhindert Ordnerbildung | `components/cc_core/src/cc_vehicle.c:66–83` |

## B Diagnose

| Kennung und Titel | Datum | Kontext | Zwänge | Entscheidung | Konsequenzen | Belegstellen |
|---|---|---|---|---|---|---|
| **ADR-0010** Aktive Lesediagnose | 20.12.2026 | Fehler abfragen | Passiver Grundzustand | Nur bestätigte W251-Abfrage aktiv | Treiber wechselt vorübergehend den Betriebszustand | `docs/CAN.md:3` `components/cc_can/diagnosis.inc:93–125` |
| **ADR-0011** Bestätigung je Sitzung | 20.12.2026 | Fehlersuche öffnen | Keine unkontrollierte Sendung | Gesonderte Bestätigung verlangen | Öffnen allein sendet nichts | `CLAUDE.md:8` `docs/W251.md:14–16` `components/cc_ui/src/page_scan.c:108–151` |
| **ADR-0012** Feste Leseanfragen | 20.12.2026 | Senden auf CAN | Keine freien Sendebefehle | Vorgegebene Anfragen und Flusskontrolle | Keine freie Sendeeingabe an der Konsole | `CLAUDE.md:8` `components/cc_core/src/obd.c:11–22` `components/cc_can/diagnosis.inc:37–52` `components/cc_console/cc_console.c:153–164` |
| **ADR-0013** Eigener ISO-TP-Empfang | 20.12.2026 | Lange Antworten | 512 Byte je Antwort | Eigene Auswertung, Bibliotheksvergleich offen. Grund nicht belegt | Kein allgemeiner Mehrfachrahmenversand | `components/cc_core/src/obd.c:24–67` `components/cc_core/include/obd.h:6–15` `docs/V0.4.0-TEST.md:8` |
| **ADR-0014** ISO 15765-4 | 20.12.2026 | Erster aktiver Umfang | 500 kbit/s | Nur 11-Bit-Kennungen. Grund nicht belegt | 29-Bit-Antworten werden verworfen | `docs/W251.md:11` `components/cc_can/diagnosis.inc:69–90` |
| **ADR-0015** Adresssuche oder Tabelle | 20.12.2026 | Steuergeräte erkennen | Fester Antwortbereich | Keine Adressabtastung, Karte aus beobachteten Antworten. Grund nicht belegt | Keine vollständige Bestandsliste | `docs/V0.4.0-TEST.md:8` `components/cc_core/src/obd.c:163–171` |
| **ADR-0016** UDS und KWP2000 | 20.12.2026 | Protokoll je Steuergerät | Nur OBD-Lesesitzung | Keine Umschaltung umgesetzt. Grund nicht belegt | Keine parallelen Dienstesätze | `docs/V0.4.0-TEST.md:8` |
| **ADR-0017** Ausbleibende Antwort | 20.12.2026 | Fehlerstatus | Kein gültiger Modus 03 | Status unbekannt ausgeben | Keine Entwarnung ohne Daten | `components/cc_core/src/obd.c:172–176` |
| **ADR-0018** Sendeversuche begrenzen | 20.12.2026 | Fehler während der Abfrage | Busfehler oder Empfangsverlust | Einzelversuch und Abbruch bei Fehler | Teilergebnis kennzeichnen | `components/cc_can/diagnosis.inc:28–52` `components/cc_can/diagnosis.inc:65–90` `components/cc_core/src/obd.c:173` |
| **ADR-0019** Passiver Neustart | 20.12.2026 | Sitzungsende | Treiberwechsel kann scheitern | Nach Ausbau des Diagnosetreibers passiv starten | Bei Fehler Neustart erforderlich | `docs/CAN.md:3` `components/cc_can/diagnosis.inc:115–125` |
| **ADR-0020** Eine Sitzung | 20.12.2026 | Gemeinsamer CAN-Treiber | Exklusiver Zugriff | Zweite Belegung sperren. Grund nicht belegt | Auch Berichtsexport meldet Belegung | `components/cc_can/diagnosis.inc:5–26` `components/cc_can/diagnosis.inc:128–150` `components/cc_console/reports.inc:4` |
| **ADR-0021** Eigenständige Diagnose | 20.12.2026 | Bedienung am Gerät | Kein Rechner, WLAN oder Karte erforderlich | Abfrage lokal starten und auswerten | Bei fehlender Zeit erscheint ein Platzhalter | `docs/W251.md:14–24` `components/cc_core/src/obd.c:157–162` `main/cc_hal_esp.c:130–138` |
| **ADR-0022** Internes Archiv | 20.12.2026 | Bericht später lesen | SD-Karte optional | Diagnosetext intern ablegen | Nach Neustart über Nummer abrufbar | `components/cc_can/reports.c:47–100` `docs/V0.4.0-TEST.md:21–23` |
| **ADR-0023** KI nur lesend | 20.12.2026 | Mehrdeutige Abkürzung | Keine eigenständigen CAN-Befehle durch künstliche Intelligenz | Reiner Lesedienst nicht nachgewiesen. Grund nicht belegt | Auch für das Kombiinstrument keine bestätigte Kilometerabfrage | `CLAUDE.md:9` `docs/V0.4.0-TEST.md:10` |

## C Zugriffsschutz und Codierung

| Kennung und Titel | Datum | Kontext | Zwänge | Entscheidung | Konsequenzen | Belegstellen |
|---|---|---|---|---|---|---|
| **ADR-0024** Schlüsselberechnung in C | 20.12.2026 | C oder Windows-Bibliothek | Keine Übernahme aus UnlockECU | Keine Portierung belegt. Grund nicht belegt | Keine Berechnung verfügbar | `docs/THIRD_PARTY.md:3` `docs/V0.4.0-TEST.md:9` |
| **ADR-0025** Auswahl der Verfahren | 20.12.2026 | Fahrzeugbezug oder Vollständigkeit | Keine übernommenen Verfahrensdaten | Keine Rangfolge belegt. Grund nicht belegt | Keine Zuordnung ableitbar | `docs/THIRD_PARTY.md:3` |
| **ADR-0026** Manuelle Schlüsseleingabe | 20.12.2026 | Ersatz für Berechnung | Kein geschützter Zugang | Keine Eingabe umgesetzt. Grund nicht belegt | Kein manueller Ersatzweg | `docs/V0.4.0-TEST.md:9` |
| **ADR-0027** Geprüfte Definitionen | 20.12.2026 | Aufnahme von Verfahren | Keine übernommenen Daten | Keine Aufnahmeregel mit Testvektoren belegt. Grund nicht belegt | Keine bestätigte Liste ableitbar | `docs/THIRD_PARTY.md:3` `docs/V0.4.0-TEST.md:9` |
| **ADR-0028** Getrennte Schnittstelle | 20.12.2026 | Schlüsselverfahren und Codierung | Beides fehlt | Trennung nicht belegt. Grund nicht belegt | Keine nutzbare Schnittstelle dokumentiert | `docs/V0.4.0-TEST.md:9` `docs/THIRD_PARTY.md:3` |
| **ADR-0029** Zugang bei Bedarf | 20.12.2026 | Geschützte Dienste | Kein Zugang implementiert | Keine bedarfsabhängige Anforderung. Grund nicht belegt | Keine Freischaltung | `docs/V0.4.0-TEST.md:9` |
| **ADR-0030** Sicherung und Wiederherstellung | 20.12.2026 | Codierblock ändern | Keine Codieränderung | Kein Rückweg implementiert. Grund nicht belegt | Bericht enthält keine Sicherung | `docs/V0.4.0-TEST.md:9` `components/cc_core/src/obd.c:172` |
| **ADR-0031** Rücklesen nach Änderungen | 20.12.2026 | Codierwerte prüfen | Keine Schreibfunktion | Keine Prüfung am Steuergerät. Grund nicht belegt | Berichtsprüfung betrifft nur Flash | `docs/V0.4.0-TEST.md:9` `components/cc_can/reports.c:47–100` |
| **ADR-0032** Alle Kilometerstände zuerst lesen | 20.12.2026 | Speicherstellen vergleichen | Keine bestätigten Kennungen | Keine Lese- oder Schreibfolge | Kilometerstände unbekannt | `docs/V0.4.0-TEST.md:10` `components/cc_core/src/obd.c:172` |
| **ADR-0033** Schreiben nur im Kombiinstrument | 20.12.2026 | Kilometerstand | Keine Schreibfunktion | Kein Ziel freigegeben. Grund nicht belegt | Auch Kombiinstrument ausgeschlossen | `docs/V0.4.0-TEST.md:10` |
| **ADR-0034** Direkter Speicherzugriff | 20.12.2026 | EEPROM im Kombiinstrument | Nur OBD-Lesedienste | Außerhalb des nachgewiesenen Umfangs. Grund nicht belegt | Kein entsprechender Dienst im Abfragesatz | `components/cc_core/src/obd.c:11–22` `docs/V0.4.0-TEST.md:8–10` |
| **ADR-0035** Warnung vor jedem Schreiben | 20.12.2026 | Bedienerbestätigung | Kein Codierweg | Keine solche Warnpflicht belegt. Grund nicht belegt | Lesebestätigung gilt nur für die Abfrage | `docs/W251.md:14–16` `docs/V0.4.0-TEST.md:9–10` |

## D Daten und Sicherheit

| Kennung und Titel | Datum | Kontext | Zwänge | Entscheidung | Konsequenzen | Belegstellen |
|---|---|---|---|---|---|---|
| **ADR-0036** CSV für SavvyCAN | 20.12.2026 | Auswertung am Rechner | Direktes Einlesen gewünscht | SavvyCAN-Spalten übernehmen | Kein eigener Umwandler nötig | `docs/SOURCES.md:30` `components/cc_core/include/cc_savvycan.h:15` |
| **ADR-0037** CRC32 und Rücklesen | 20.12.2026 | Berichte sichern | Beschädigte Bytes erkennen | Prüfsumme bilden und Inhalt vergleichen | Fehlerhafte Daten werden abgewiesen | `components/cc_can/reports.c:47–100` `tools/ToCa-Export.html:29–39` |
| **ADR-0038** Keine automatische Formatierung | 20.12.2026 | SD-Karte einbinden | Einbindung kann scheitern | Formatieren bei Fehler ausgeschaltet. Grund nicht belegt | Keine automatische Neueinrichtung | `CLAUDE.md:12` `components/toca_bsp/src/toca_sd.c:53` |
| **ADR-0039** Aufzeichnungen erhalten | 20.12.2026 | Dateinamen vergeben | Bestehende Nummern | Höchste Nummer erhöhen, CSV und Text exklusiv anlegen | Markierungsdatei öffnet zuerst mit w, danach mit a | `components/cc_storage/cc_storage.c:107–123` `components/cc_storage/cc_storage.c:180–184` `components/cc_storage/cc_storage.c:225–231` `components/cc_storage/cc_storage.c:268–285` |
| **ADR-0040** WLAN-Zugangsdaten | 20.12.2026 | Verbindungsaufbau | Vertrauliche Daten | Keine Passwortausgabe im untersuchten Verbindungsweg. Grund nicht belegt | NVS bleibt unverschlüsselt | `components/cc_ui/src/network.c:68–124` `components/cc_ui/src/network.c:138–215` `docs/V0.4.0-TEST.md:7` |
| **ADR-0041** Suchverweise ohne FIN | 20.12.2026 | Fehlersuche | Berichte enthalten Fahrzeugdaten | Nur Baureihe und Suchthema oder Fehlercode einsetzen. Grund nicht belegt | Identifikation bleibt außerhalb der Suchanfrage | `components/cc_core/src/obd.c:191–202` `components/cc_storage/cc_storage.c:236–245` |
| **ADR-0042** Unbekannte Fehler | 20.12.2026 | Begrenzte Textauswahl | Keine erfundenen Fahrzeugdaten | Code und Rohbytes mit allgemeinem Hinweis erhalten | Ursache bleibt offen | `CLAUDE.md:7` `components/cc_core/src/obd.c:87–130` `components/cc_core/src/obd.c:191–199` |
| **ADR-0043** Lokale Fehlerhinweise | 20.12.2026 | Auswertung ohne Netz | Kleine Auswahl | Lokale Texte statt automatischer Netzabfrage. Grund nicht belegt | Suchverweise ergänzen Hinweise | `components/cc_core/src/obd.c:87–130` `components/cc_core/src/obd.c:191–199` |

## E Oberfläche

| Kennung und Titel | Datum | Kontext | Zwänge | Entscheidung | Konsequenzen | Belegstellen |
|---|---|---|---|---|---|---|
| **ADR-0044** Dunkle Farben ohne Blau | 20.12.2026 | Bildschirmgestaltung | Projektvorgabe | Dunkle Flächen mit rotem Akzent. Grund nicht belegt | Grün und Bernstein kennzeichnen Zustände | `CLAUDE.md:11` `components/cc_ui/src/cc_ui_priv.h:10–20` |
| **ADR-0045** Verschieben statt Verkleinern | 20.12.2026 | Lange Inhalte | Begrenzte Breite | Spalten, Umbruch und vertikales Verschieben | Lange Seiten am Gerät prüfen | `components/cc_ui/src/cc_ui.c:149–166` `components/cc_ui/src/cc_widgets.c:10–30` `docs/V0.4.0-TEST.md:16–18` |
| **ADR-0046** Untergrenze von 22 Bildpunkten | 20.12.2026 | Lesbarkeit | Auch kleinere Schriften deklariert | Keine allgemeine Untergrenze nachgewiesen. Grund nicht belegt | Verwendung je Seite prüfen, Deklaration allein beweist keine Nutzung | `components/cc_ui/src/cc_ui_priv.h:22–27` `components/cc_ui/src/cc_ui.c:138–139` `docs/V0.4.0-TEST.md:17–18` |
| **ADR-0047** Hochformat 480 × 800 | 20.12.2026 | Physisch 800 × 480 | RGB-Ausgabe ohne MADCTL | Software dreht Bild und rechnet Berührung zurück | Zusätzlicher Zeichenpuffer im PSRAM | `docs/HARDWARE.md:3` `docs/V0.4.0-TEST.md:5` |

## Abgewählt, weil

| Alternative | Grund und Folge | Beleg |
|---|---|---|
| Paketbezug für den GT911 und `esp_lvgl_adapter` | Paketquelle nicht erreichbar. Eingebundener Treiber und eigene Anbindung reduzieren Abhängigkeiten. | `docs/DEVLOG.md:13–14` |
| Bisherige Registrierung des Bildschirmrückrufs | Registrierung scheitert mit `ESP_ERR_INVALID_ARG`. | `CHANGELOG.md:26–29` |
| Ausschließliche SD-Ablage der Diagnose | Bericht muss auch ohne Karte nach Neustart abrufbar sein. | `docs/V0.4.0-TEST.md:21–23` |
| Eigenes CSV-Format | Vorhandenes Format lässt sich direkt in SavvyCAN laden. | `docs/SOURCES.md:30` |
| Unmittelbarer Text für bytegenauen USB-Export | Zeilenumwandlung und Rückecho können die Übertragung beeinflussen. Hexadezimalpaare erhalten die Bytes. | `components/cc_console/reports.inc:19–35` |
| Entwarnung bei ausbleibender Antwort | Ohne gültigen Modus 03 fehlt eine Aussage zum Fehlerspeicher. | `components/cc_core/src/obd.c:173–176` |
| Übernahme der genannten GPL-Bibliotheken | Lizenzbindung des Gesamtprojekts. | `docs/SOURCES.md:32` |
| `odxtools` auf dem Gerät | Python-Werkzeug läuft dort laut Quellenliste nicht. | `docs/SOURCES.md:33` |
| Kopie der Fehlertexte aus SAE J2012 | Übernahme der Normtexte unzulässig laut Quellenliste. | `docs/SOURCES.md:36` |
| Direkte YouTube-Abfrage | Erfordert einen Zugangsschlüssel. | `docs/SOURCES.md:37` |
| Markenlogos und unbelegte Fahrzeugsignale | Markenrecht beziehungsweise fehlende Messung oder Quelle. | `docs/SOURCES.md:40–41` |

Für die übrigen Gegenentwürfe mit fehlender Begründung gilt der jeweilige ADR-Eintrag. Fehlende Umsetzung allein belegt keine bewusste Ablehnung.
