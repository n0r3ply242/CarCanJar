# Schutzmaßnahmen und Grenzen

## Wer darf senden?

Beim Start hört TWAI nur zu. So kann die Beobachtung ohne eigene Diagnoseanfragen beginnen. Das Öffnen der Fehlersuche allein startet keine Übertragung. `docs/CAN.md:3` `docs/W251.md:14–16`

Erst die zweite Bestätigung startet den begrenzten Abfragesatz. Die Sitzung beansprucht den CAN-Zugang exklusiv innerhalb der Anwendung. Andere angeschlossene Geräte erfasst diese Sperre nicht. `components/cc_ui/src/page_scan.c:108–151` `components/cc_can/diagnosis.inc:5–26` `components/cc_can/diagnosis.inc:128–150` `components/cc_core/src/obd.c:11–22`

Die Übertragung nutzt einen einzelnen Sendeversuch pro Nachricht. Fehlerzähler und Betriebszustand begrenzen die Fortsetzung. Die Rückkehr zum passiven Empfang kann scheitern. Die Abbruchmeldung zusammen mit dem Teilergebnis prüfen. `components/cc_can/diagnosis.inc:28–52` `components/cc_can/diagnosis.inc:93–125` `components/cc_core/src/obd.c:172–176`

## Was belegt ein Bericht?

Ohne gültige Antwort auf Modus 03 bleibt der Fehlerstatus unbekannt. Zündung, Adapter und Protokoll prüfen. Auch eine Negativantwort kann eine Kennung auf der Karte sichtbar machen. `components/cc_core/src/obd.c:163–176`

Das Gerät schreibt den Text vor dem Kopf und liest den Bericht zur Kontrolle zurück. Die CRC32 prüft die gespeicherten Bytes. Der Export prüft die Übertragung erneut. Diese Vergleiche prüfen weder die Herkunft der Antwort noch die Ursache des Fehlers. `components/cc_can/reports.c:47–100` `tools/ToCa-Export.html:29–39` `components/cc_core/src/obd.c:211–212`

## Welche Daten bleiben erhalten?

Interne Berichte sind unverschlüsselt und können Fahrzeugdaten enthalten. Die Suchanfragen enthalten Baureihe und Fehlercode. Auch Ordnernamen auf der SD-Karte können das Fahrzeug identifizieren. `docs/W251.md:24` `components/cc_core/src/obd.c:190–203` `components/cc_core/src/cc_vehicle.c:10–53`

Die WLAN-Profile liegen unverschlüsselt im NVS. Nur vertrauenswürdige Testnetze verwenden. `docs/V0.4.0-TEST.md:7` `components/cc_ui/src/network.c:14–42`

## Geschützte Zugriffe und Rückweg

Die Software ändert keine Codierung. Für eine anderweitig fehlerhaft geschriebene Konfiguration bietet sie weder eine Sicherung des alten Blocks noch eine Wiederherstellung. Ein Diagnosebericht ist dafür ungeeignet. `docs/V0.4.0-TEST.md:9–11` `components/cc_core/src/obd.c:172`

Es gibt keinen Schlüsselversuch durch diese Version. Für NRC `0x33` erscheint „Zugriff verweigert“. Eine Sperrdauer oder verbleibende Versuche lassen sich daraus nicht ablesen. `docs/V0.4.0-TEST.md:9` `components/cc_diag/cc_diag.c:3–17` `components/cc_core/src/obd.c:181–189`
