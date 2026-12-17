# Entwicklung

## Voraussetzungen
- ESP-IDF **v5.5.x** (getestet: v5.5.7; Waveshare validiert v5.5.2) – https://docs.espressif.com/projects/esp-idf/en/v5.5.2/esp32s3/get-started/
- Submodule: `git submodule update --init` (LVGL v9.5.0)
- Simulator: CMake ≥ 3.16, C-Compiler, SDL2-Dev (`apt install libsdl2-dev`)

## Firmware
```bash
idf.py set-target esp32s3
idf.py build
idf.py -p /dev/ttyACM0 flash monitor
```
Alternativ ein Image: `idf.py merge-bin -o carcanjar_merged.bin` → mit esptool bei `0x0` flashen:
```bash
python -m esptool --chip esp32s3 -p /dev/ttyACM0 -b 460800 write-flash 0x0 build/carcanjar_merged.bin
```
Partitionen: `partitions.csv` (factory 7 MB). Details, Windows-Anleitung und Flash-Adressen: [FLASHING.md](FLASHING.md).

## USB-Konsole
`idf.py monitor` → Prompt `carcanjar>`. Befehle: `info`, `can`, `can_start [bitrate]`, `can_stop`, `can_table`, `stream on|off`, `sd`, `log_start`, `log_stop`, `marker <text>`, `ls`.

## Simulator
```bash
cmake -B build-sim -S simulator
cmake --build build-sim -j
./build-sim/carcanjar_sim                 # SDL-Fenster 800x480
./build-sim/carcanjar_sim --screenshots out/   # Headless, PPM je Seite
ctest --test-dir build-sim                 # Host-Tests cc_core
```
Simulierte CAN-Daten sind **frei erfunden** und im UI mit „SIM“ markiert.

## Screenshots aktualisieren
Nach UI-Änderungen: `--screenshots`, PPM → PNG (z. B. Pillow), nach `docs/screenshots/`.

## Fonts
`tools/fonts/gen_fonts.sh` (benötigt `npx lv_font_conv@1.5.3`). Neue Icons dort + in `components/cc_ui/include/cc_icons.h` eintragen.
