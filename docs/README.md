# CarCanJar auf dem ToCa

CarCanJar macht das Waveshare-Gerät mit ESP32-S3 zum CAN-Lesegerät. `docs/W251.md:11`
Im passiven Betrieb zeichnet es Nachrichten auf der SD-Karte auf. `components/cc_storage/cc_storage.c:128–209`
Für den W251 fragt es nach Bestätigung abgasbezogene Fehler ab und speichert das Ergebnis intern. `docs/W251.md:14–24`

## Funktionsumfang von 0.4.0

Alle Quellverweise beziehen sich auf [Commit 3b107c238](https://github.com/n0r3ply242/CarCanJar/commit/3b107c2389631dec02bad101b74d011eab97abc3) auf `feature/toca-0.4.0`. `CHANGELOG.md:1–13`

Die Karte zeigt Antworten auf feste Anfragen. Eine vollständige Steuergeräteliste, Fehlerlöschen, Codieren, Kilometerstände und Airbag-Diagnose sind nicht verfügbar. `docs/V0.4.0-TEST.md:8–11`

## Wegweiser

- [Einstieg](README.md) ordnet die Möglichkeiten des Geräts ein.
- [Betrieb](BETRIEB.md) führt vom Flashen bis zur Sicherung eines Berichts.
- [Sicherheit](SICHERHEIT.md) erklärt Abbruchgründe und Aussagekraft.
- [Architektur](ARCHITEKTUR.md) verfolgt den Datenweg zwischen den Prozessorkernen.
- [Entscheidungen](ENTSCHEIDUNGEN.md) trennt umgesetzte Entscheidungen von offenen Vorschlägen.
- [Protokoll](PROTOKOLL.md) beschreibt Felder und Übertragungsformate.
- [Glossar](GLOSSAR.md) erklärt die Kürzel.
- [Prüfliste](V0.4.0-TEST.md) führt die offenen Geräteversuche auf.
