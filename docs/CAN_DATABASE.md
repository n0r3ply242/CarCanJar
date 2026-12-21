# Diagnoseadressdaten und Quellen

## Historischer T1.0.0-Stand
- W251 eigene Beobachtung im Chat mit V0.4.0: 500 kbit/s, 11 Bit, OBD-Antworten 0x7E8 / 0x7E9. Steuergeräteidentität unbestätigt.
- ISO 15765-4: 11-Bit-Funktionsanfrage 0x7DF, Antwortbereich 0x7E8–0x7EF; physische Flusskontrolle passend zum Responder.
- W251 Diagnose-CAN: 500 kbit/s, ZGW: https://diagnostdata.com/mercedes-benz/r-class/w251-facelift-2007-2010/remont/communication-devices/network-configurations-251-chassis/other/
- W639: noch keine verifizierten eigenen Kommunikationsparameter.
- Referenz-Kandidaten für W211 aus https://github.com/rnd-ash/mb-w211-pc/blob/main/can_spec_canb.txt (Blob 5951724f5ab81ead10e9d5732aef000c87ce77d3) und https://github.com/rnd-ash/mb-w211-pc/blob/main/can_spec_canc.txt (Blob 69d50a56cb2581b4d916130ac699527641676c50). TX/RX mit passendem D_RQ_/D_RS_-Namen, keine MOST-Subadressen. Nur Faktenwerte, kein GPL-Quellcode. In cc_mercedes als dokumentarische Referenz, ausschließlich passiver Vergleich, NICHT für W251/W639 freigegeben.
- https://github.com/rnd-ash/OpenVehicleDiag/blob/main/SCHEMA.md beschreibt Baudrate, Adresspaar, Transport und Diagnoseserver; keine passende Fahrzeugdatenbank.
- https://github.com/mercedes-benz/odxtools/blob/main/LICENSE (MIT): PC-Datenaufbereitung künftig mit rechtmäßig verfügbaren ODX-Dateien; keine Herstellerdaten enthalten.
- TWAI: https://docs.espressif.com/projects/esp-idf/en/v5.5-beta1/esp32s3/api-reference/peripherals/twai.html ; exakte API geprüft: https://github.com/espressif/esp-idf/blob/v5.5.7/components/hal/include/hal/twai_types_deprecated.h
- https://github.com/rnd-ash/mercedes-hacking-docs (Community, nicht als fahrzeugspezifische Freigabe geeignet). Keine auf unbestätigten Quellen beruhenden Wake-up-Nachrichten.

## T1.0.1 – Adressquellen
59 deduplizierte TX/RX-Paare (56 aus den W211- und W203/W209/W211/W219-Tabellen, zusätzlich 3 aus W204-Subbus). 16 paarweise belegte MOST-Sonderadressen separat, nicht aktiv getestet. Referenznamen nie als Fahrzeugidentifizierung verwenden. Die Bitmaske in `mb_refs.inc` und `mb_most.inc` ordnet Quellen in folgender Reihenfolge zu:
0. https://github.com/rnd-ash/mb-w211-pc/blob/main/can_spec_canb.txt
1. https://github.com/rnd-ash/mb-w211-pc/blob/main/can_spec_canc.txt
2. https://github.com/rnd-ash/W203-canbus/blob/master/DAT_TRANSLATOR/DECODED/w203_w209%20CAN%20B%20ENGLISH.txt
3. https://github.com/rnd-ash/W203-canbus/blob/master/DAT_TRANSLATOR/DECODED/w203_w209%20CAN%20C%20ENGLISH.txt
4. https://github.com/rnd-ash/W203-canbus/blob/master/DAT_TRANSLATOR/DECODED/w211_w219%20CAN%20C%20ENGLISH.txt
5. https://github.com/rnd-ash/ultimate-nag52-fw/blob/dev/lib/egs53_ecus/can_data.txt

Nur faktische Adresswerte, keine fremden Codeimplementierungen übernommen. Zusätzliche Quellen:
- ISO 15765-4:2011/Amd.1:2013, Tabelle 9: OEM-Zielbereiche 00–32, 34–EF (239); andere Werte werden konservativ ausgeschlossen. https://preview.sist.si/sist-preview/59867/f2037a509c12412286d5010b5b800e5f/ISO-15765-4-2011-Amd-1-2013.pdf
- Normal fixed: https://eclipse-openbsw.github.io/openbsw/sphinx_docs/libs/bsw/docan/doc/user/normalfixedaddressing.html
- KWP2000 1A 90: DaimlerChrysler KWP2000 Requirements Definition 2.2, 2002, Tabelle 3.7.2-1. https://andrewrevill.co.uk/referencelibrary/OBDII%20Specifications%20-%20KWP2000%20DaimlerChrysler%202002.pdf
- OpenVehicleDiag: https://github.com/rnd-ash/OpenVehicleDiag/blob/main/app_rust/src/windows/diag_scanner.rs (experimentelle unvollständige ISO-TP-Erkennung nicht übernommen).
