# ToCa 0.4.0

Classic CAN bleibt im Startzustand passiv. Nur die bestätigte W251-OBD-Leseabfrage ist aktiv. Die Antwortkarte weist unbekannte Funktionen ausdrücklich aus.

[Abnahme](V0.4.0-TEST.md)

# CAN in CarCanJar

## Grundsatz
- TWAI-Controller des ESP32-S3, Transceiver TJA1051T/3, Pins TX 15 / RX 16 ([HARDWARE.md](HARDWARE.md)).
- Ab V0.3.0 startet CAN passiv. Die einzige Ausnahme ist die explizit bestätigte W251-OBD-Leseabfrage, siehe [W251](W251.md).
- Keine freie Sende-API. Aktive Sitzung mit Single-Shot, festen Leseanfragen und ISO-TP-Flusskontrolle.
- KI-Funktionen dürfen nie CAN-Befehle ausführen.
- Quelle Treiber: ESP-IDF TWAI (legacy `driver/twai.h`), https://docs.espressif.com/projects/esp-idf/en/v5.5.2/esp32s3/api-reference/peripherals/twai.html

## Bitraten
Wählbar: 100k, 125k, 250k, 500k, 800k, 1M. Profile starten mit **500 kbit/s** – das ist nur der übliche OBD-Wert nach ISO 15765-4 (250/500 kbit/s). **Fahrzeugspezifische Bitraten für W639/W251 sind nicht verifiziert** und müssen am Fahrzeug bestätigt werden.

## Empfangspfad
1. ISR (IRAM) → TWAI-RX-Queue (512)
2. RX-Task (Core 0, Priorität `configMAX_PRIORITIES-3`) → Zeitstempel µs → Ringpuffer 8192 Frames im PSRAM (ein Schreiber, mehrere Leser)
3. Leser (Sniffer-UI, Logger, USB-Stream) erkennen Überholung → Zähler „verloren“. Die Aufnahme hängt nicht an der Displayaktualisierung.
4. Verlorene Frames im Controller: `rx_missed_count` + `rx_overrun_count` aus `twai_get_status_info`.

## Busauslastung
Schätzung ohne Bit-Stuffing: Standard 47 + 8·DLC Bit, Extended 67 + 8·DLC Bit (inkl. Interframe-Space), bezogen auf die Bitrate. Angezeigt mit „*“ (Schätzung).

## Log-Format (SavvyCAN, GVRET-CSV)
Geprüft gegen SavvyCAN `framefileio.cpp` (MIT), https://github.com/collin80/SavvyCAN

```
Time Stamp,ID,Extended,Dir,Bus,LEN,D1,D2,D3,D4,D5,D6,D7,D8
1234567,00000100,false,Rx,0,8,01,02,03,04,05,06,07,08,
```
Zeitstempel µs ab Aufnahmebeginn. Marker in separater Datei `can_NNNN_marker.csv` (`Time Stamp,Marker`).

## Signal-Labor
Referenzaufnahme (Ruhezustand) → Ereignisaufnahme (z. B. Taste drücken) → Analyse:
- Bytes, die sich schon in der Referenz ändern, gelten als **Rauschen** und werden ausgeblendet.
- Bytes, die sich nur im Ereignis ändern, werden gelistet; neue IDs gesondert.
- Hinweise auf Zähler/Prüfsummen sind Heuristik, keine Fahrzeugdaten.

## Nicht enthalten (bewusst)
Senden, Replay, OBD2-Anfragen, UDS. Erst nach Sicherheitskonzept und ausdrücklicher Freigabe (siehe ROADMAP).
