# T1.0.1

Nur erfolgreiche CI-Artefakte verwenden: `CarCanJar-T1.0.1-merged.bin` an 0x0, SHA256SUMS prüfen. Fahrzeug trennen, Scanberichte exportieren. Kein Erase all.

# T1.0.0 (Test)

Vor dem Flashen Berichte per USB sichern und Fahrzeug trennen. Nur das erfolgreich gebaute Release-Asset `CarCanJar-T1.0.1-merged.bin` bei 0x0 verwenden. Kein zusätzliches vollständiges Löschen. Fahrzeugtest siehe [Scanablauf](SCAN_PROCEDURE.md).

# ToCa 0.4.0

Vorher Berichte sichern. Ohne Fahrzeug carcanjar_v0.4.0_merged.bin bei 0x0 flashen. Kein Erase all. Einstellungen können durch das vollständige Image verloren gehen. Partitionen und USB-Export unverändert.

[Abnahme](V0.4.0-TEST.md)

# Firmware flashen

## Dateien im Release
| Datei | Adresse | Inhalt |
|---|---|---|
| `CarCanJar-T1.0.1-merged.bin` | **0x0** | Komplettes Image (Bootloader + Partitionstabelle + App) – **empfohlen** |
| `bootloader.bin` | 0x0 | Bootloader |
| `partition-table.bin` | 0x8000 | Partitionstabelle (`partitions.csv`) |
| `carcanjar.bin` | 0x10000 | Anwendung |

Flash-Parameter (aus `build/flash_args`): `--flash-mode dio --flash-freq 80m --flash-size 16MB`, Chip `esp32s3`.

## Windows – Variante A: im Browser (ohne Installation)
1. Gerät per USB-C mit dem PC verbinden.
2. **Chrome oder Edge** öffnen: https://espressif.github.io/esptool-js/ (offizielles Espressif-Tool, Web Serial).
3. Baudrate `460800` → **Connect** → COM-Port des Geräts wählen.
4. Flash Address `0x0`, Datei `CarCanJar-T1.0.1-merged.bin` wählen → **Program**.
5. Nach „Leaving…“ die Taste **RESET** drücken oder USB kurz trennen.

## Windows – Variante B: esptool (Kommandozeile)
1. Python 3 installieren (https://www.python.org/downloads/windows/, Haken „Add python.exe to PATH“).
2. Eingabeaufforderung öffnen:
   ```bat
   pip install esptool
   ```
3. COM-Port im Geräte-Manager unter „Anschlüsse (COM & LPT)“ ablesen, z. B. `COM5`.
4. Flashen:
   ```bat
   python -m esptool --chip esp32s3 -p COM5 -b 460800 write-flash 0x0 CarCanJar-T1.0.1-merged.bin
   ```
   Einzeldateien statt Komplettimage:
   ```bat
   python -m esptool --chip esp32s3 -p COM5 -b 460800 write-flash --flash-mode dio --flash-freq 80m --flash-size 16MB 0x0 bootloader.bin 0x8000 partition-table.bin 0x10000 carcanjar.bin
   ```
   Ältere esptool-Versionen (v4) schreiben `write_flash` statt `write-flash`.

## Linux / macOS
```bash
python3 -m esptool --chip esp32s3 -p /dev/ttyACM0 -b 460800 write-flash 0x0 CarCanJar-T1.0.1-merged.bin
```

## Wenn das Gerät nicht erkannt wird
- Anderes USB-Kabel (Datenkabel, nicht nur Laden).
- Download-Modus erzwingen: GPIO0 beim Reset auf Low (ESP32-S3-Bootmodus, Quelle: https://docs.espressif.com/projects/esptool/en/latest/esp32s3/advanced-topics/boot-mode-selection.html). Auf Boards mit BOOT-/RESET-Taste: BOOT halten, RESET drücken, BOOT loslassen. Ob die BOX-Variante die Tasten zugänglich hat, ist noch **nicht geprüft**.
- Prüfsumme vergleichen: `certutil -hashfile CarCanJar-T1.0.1-merged.bin SHA256` (Windows) mit `SHA256SUMS.txt` aus dem Release.

## Nach dem Flashen
USB-Konsole (USB-Serial-JTAG, Baudrate egal; Terminal z. B. PuTTY oder `idf.py monitor`) → Prompt `carcanjar>` → `info`, `can`.

Quellen: esptool-Doku https://docs.espressif.com/projects/esptool/en/latest/esp32s3/ · esptool-js https://github.com/espressif/esptool-js (Apache-2.0)
