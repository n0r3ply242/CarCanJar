#!/usr/bin/env bash
# Erzeugt die LVGL-Schriften für CarCanJar (deutsche Umlaute + Icons).
# Benötigt: Node.js + lv_font_conv (https://github.com/lvgl/lv_font_conv, MIT)
#   npm i -g lv_font_conv@1.5.3
# Quellen der Schriften (liegen im LVGL-Submodule):
#   Montserrat-Medium.ttf  – SIL Open Font License 1.1
#   FontAwesome5-Solid+Brands+Regular.woff (Font Awesome Free 5.9.0) – CC BY 4.0 (Icons)
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
SRC="$ROOT/components/lvgl/scripts/built_in_font"
OUT="$ROOT/components/cc_ui/fonts"
CONV="${LV_FONT_CONV:-lv_font_conv}"
TEXT_RANGE="0x20-0x7E,0xA0-0xFF,0x2013,0x2014,0x2022,0x2026,0x203A,0x20AC,0x2192"
# LVGL-Standardsymbole (LV_SYMBOL_*, aus lvgl/scripts/built_in_font/built_in_font_gen.py)
LV_SYMBOLS="61441,61448,61451,61452,61453,61457,61459,61461,61465,61468,61473,61478,61479,61480,61502,61507,61512,61515,61516,61517,61521,61522,61523,61524,61543,61544,61550,61552,61553,61556,61559,61560,61561,61563,61587,61589,61636,61637,61639,61641,61664,61671,61674,61683,61724,61732,61787,61931,62016,62017,62018,62019,62020,62087,62099,62212,62189,62810,63426,63650"
# Icons (Font Awesome 5.9 Codepoints), siehe components/cc_ui/include/cc_icons.h
ICONS="0xF3FD,0xF071,0xF2DB,0xF1DE,0xF550,0xF1C0,0xF5DC,0xF7D9,0xF013,0xF5B6,0xF1B9,0xF1E6,0xF015,0xF060,0xF05A,0xF04C,0xF04B,0xF04D,0xF0C7,0xF56E,0xF02E,0xF0B0,0xF7C2,0xF287,0xF1EB,0xF5DF,0xF2C9,0xF00C,0xF00D,0xF054,0xF077,0xF078,0xF72E,0xF3ED,0xF111,0xF023,0xF0C3,0xF029,0xF167,0xF017,0xF1F8,0xF021,0xF03A,0xF06A,0xF002,0xF0E7,0xF02D,0xF0A0,0xF538,0xF121,0xF188,0xF185,0xF133,0xF120,0xF05E,0xF362,0xF201,0xF1DA,0xF15C,0xF544,0xF519,0xF0AD"
gen() { # name size withicons
  local args=(--bpp 4 --size "$2" --format lvgl --no-compress --lv-include lvgl.h
              --font "$SRC/Montserrat-Medium.ttf" -r "$TEXT_RANGE")
  if [ "$3" = 1 ]; then args+=(--font "$SRC/FontAwesome5-Solid+Brands+Regular.woff" -r "$ICONS,$LV_SYMBOLS"); fi
  "$CONV" "${args[@]}" -o "$OUT/$1.c"
}
gen cc_font_14 14 1
gen cc_font_18 18 1
gen cc_font_24 24 1
gen cc_font_32 32 1
gen cc_font_48 48 0
# Reine Icon-Schrift für die Menü-Kacheln
"$CONV" --bpp 4 --size 44 --format lvgl --no-compress --lv-include lvgl.h \
  --font "$SRC/FontAwesome5-Solid+Brands+Regular.woff" -r "$ICONS" -o "$OUT/cc_icons_44.c"
echo "Fonts erzeugt in $OUT"
