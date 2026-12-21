# Diagnoseadressdaten und Quellen
- W251 eigene Beobachtung im Chat mit V0.4.0: 500 kbit/s, 11 Bit, OBD-Antworten 0x7E8 / 0x7E9. Steuergeräteidentität unbestätigt.
- ISO 15765-4: 11-Bit-Funktionsanfrage 0x7DF, Antwortbereich 0x7E8–0x7EF; physische Flusskontrolle passend zum Responder.
- W251 Diagnose-CAN: 500 kbit/s, ZGW: https://diagnostdata.com/mercedes-benz/r-class/w251-facelift-2007-2010/remont/communication-devices/network-configurations-251-chassis/other/
- W639: noch keine verifizierten eigenen Kommunikationsparameter.
- Referenz-Kandidaten für W211 aus https://github.com/rnd-ash/mb-w211-pc/blob/main/can_spec_canb.txt (Blob 5951724f5ab81ead10e9d5732aef000c87ce77d3) und https://github.com/rnd-ash/mb-w211-pc/blob/main/can_spec_canc.txt (Blob 69d50a56cb2581b4d916130ac699527641676c50). TX/RX mit passendem D_RQ_/D_RS_-Namen, keine MOST-Subadressen. Nur Faktenwerte, kein GPL-Quellcode. In cc_mercedes als dokumentarische Referenz, ausschließlich passiver Vergleich, NICHT für W251/W639 freigegeben.
- https://github.com/rnd-ash/OpenVehicleDiag/blob/main/SCHEMA.md beschreibt Baudrate, Adresspaar, Transport und Diagnoseserver; keine passende Fahrzeugdatenbank.
- https://github.com/mercedes-benz/odxtools/blob/main/LICENSE (MIT): PC-Datenaufbereitung künftig mit rechtmäßig verfügbaren ODX-Dateien; keine Herstellerdaten enthalten.
- TWAI: https://docs.espressif.com/projects/esp-idf/en/v5.5-beta1/esp32s3/api-reference/peripherals/twai.html ; exakte API geprüft: https://github.com/espressif/esp-idf/blob/v5.5.7/components/hal/include/hal/twai_types_deprecated.h
- https://github.com/rnd-ash/mercedes-hacking-docs (Community, nicht als fahrzeugspezifische Freigabe geeignet). Keine auf unbestätigten Quellen beruhenden Wake-up-Nachrichten.
