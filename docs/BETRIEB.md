# Betrieb des ToCa

## Inbetriebnahme und Flashen

Das Zielgerät ist die Waveshare ESP32-S3-Touch-LCD-4.3B-BOX mit 16 MB Flash und 8 MB PSRAM. Der Nachweis am Fahrzeug steht aus. `docs/W251.md:11` `docs/V0.4.0-TEST.md:8`

1. Berichte sichern und Einstellungen festhalten. Die vollständige Firmware kann Einstellungen zurücksetzen. `docs/FLASHING.md:3`
2. Vom Fahrzeug trennen. Im Browser seriell verbinden und `carcanjar_v0.4.0_merged.bin` ab `0x0` schreiben. Gesamtlöschung ausgeschaltet lassen. Der Dateiname in der älteren W251-Anleitung gehört zu 0.3.0. `docs/FLASHING.md:3` `docs/FLASHING.md:18–25` `docs/W251.md:13`
3. Nach dem Neustart Ausrichtung, Berührung an allen Ecken, Lesbarkeit und Tastatur prüfen. `docs/V0.4.0-TEST.md:16–23`
4. Vor dem Fahrzeugversuch mit bekannten Fehlern am OBD-Simulator Empfang, Abbruch, passiven Neustart und Export nach Kaltstart prüfen. `docs/W251.md:14`

## Grenzen am Fahrzeug

Das Profil W251 allein bestätigt kein Protokoll. Voraussetzung sind ISO 15765-4 mit 11 Bit und 500 kbit/s sowie ein geprüfter Adapter. Nur die abgasbezogene Leseabfrage ist vorgesehen. `docs/W251.md:11–16`

Versorgung und Masse fachgerecht prüfen lassen. OBD-Spannung niemals direkt an USB, 5 V oder Logikanschlüsse legen. Den zusätzlichen 120-Ohm-Abschluss ausschalten. `docs/W251.md:15`

**Kein zweiter Tester während der Sitzung.** Die Auswertung ordnet Antworten nach Kennung und laufender Abfrage zu. Eine passende Antwort auf eine fremde Anfrage könnte dadurch im Bericht landen. Das ist ein aus dem Empfangspfad abgeleitetes Risiko. `docs/W251.md:15` `components/cc_can/diagnosis.inc:54–90` `components/cc_core/src/obd.c:24–67`

## Fehler auslesen

Fahrzeug gegen Wegrollen sichern, Zündung einschalten, Motor auslassen und Aufzeichnung stoppen. Über **W251 → Fehlersuche → W251 auslesen → Jetzt auslesen** bestätigen. Auf Abschluss und Berichtsnummer warten. `docs/W251.md:16` `components/cc_ui/src/page_scan.c:108–151`

Bei Busfehler abbrechen und Verbindung prüfen. Keine Wiederholungsschleife starten. Scheitert der passive Neustart, Gerät neu starten. `docs/W251.md:16` `components/cc_can/diagnosis.inc:93–125`

## Ergebnis sichern

Auch abgebrochene Versuche können einen Platz belegen. Nach dem Trennen vom Fahrzeug wichtige Berichte über USB mit `tools/ToCa-Export.html` oder der Konsole bei 115200 Bit/s sichern. `reports` listet Nummern auf, `reports <Nummer>` zeigt den Text. `docs/W251.md:24–26` `components/cc_console/reports.inc:1–21`
