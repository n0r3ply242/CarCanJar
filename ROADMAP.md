# T1.0.0 / M1.0.0

T1.0.0: Universal-Flächenscan, JSON-Export und praktische Fahrzeugtests. UDS/KWP2000 erst mit nachgewiesenen Diagnoseadresspaaren und Transporten. M1.0.0 erst nach Abnahme per Pull Request. Siehe [Versionierung](docs/VERSIONING.md).

# Roadmap

Grundsatz: erst messen und verstehen (passiv), dann – kontrolliert und freigegeben – aktiv kommunizieren.

## V0.1.0 – Grundsystem ✅
Display, Touch, Navigation, Fahrzeugauswahl, passiver CAN-Sniffer, Signal-Labor (Differenz), SD-Logger, USB-Konsole, Simulator.

## V0.2.0 – Hardware-Inbetriebnahme & Komfort
- Test auf echter Hardware, Feinabstimmung Touch/Timing, Messung der CAN-Last-Grenzen
- RTC PCF85063A (Datum/Uhrzeit, Zeitstempel in Dateinamen)
- SavvyCAN-Live-Anbindung über USB (GVRET-Protokoll, Basis ESP32RET, MIT)
- Signal-Labor: Signale benennen, Signalbibliothek je Fahrzeug (JSON auf SD), Import/Export
- Vergleich mehrerer Aufzeichnungen

## V0.3.0 – OBD2 (aktiv, freigegeben)
- Sicherheitskonzept „Senden“: zweistufige Freigabe, nur Diagnose-IDs (ISO 15765-4), Rate-Limit
- OBD2-Modus 01 (Live-Daten) → Dashboard mit echten Messwerten
- OBD2-Modus 03/07 Fehlerspeicher, lokale deutsche DTC-Datenbank (SAE J2012) auf SD
- Diagnoseberichte auf SD

## V0.4.0 – Steuergeräte & Herstellerdiagnose
- UDS/KWP-Identifikation, Steuergeräteübersicht
- Auswertung von ODX/PDX-Daten am PC (mercedes-benz/odxtools, MIT) → Export für das Gerät

## Später
- KI-Diagnose über PC/MCP (nur lesend), WLAN-Übertragung, Display-Fernanzeige/Screenshots
- Steuerung/Stellgliedtests nur mit Sicherheitsfreigabe, Prüfstandmodus getrennt
- Kontrolliertes Löschen von Fehlercodes
