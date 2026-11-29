#!/bin/sh
# Runs MinUI's launcher on macOS against a fake SD card with a mock game library.
#
#   tools/preview.sh                 open it; arrows move, S = A, A = B (see workspace/macos/platform/platform.h)
#   tools/preview.sh record <out>    play the demo script below and save every frame to <out>/NNNNN.bmp
#
# Needs: brew install sdl2 sdl2_image sdl2_ttf
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd)
SD="$ROOT/build/preview-sd"
BIN="$ROOT/build/preview/minui"

# --- fake SD card -----------------------------------------------------------
rm -rf "$SD"
mkdir -p "$SD/.system/macos/paks/Emus" "$SD/.userdata/macos" "$SD/.userdata/shared/.minui" "$SD/Tools/macos"
cp -R "$ROOT/skeleton/SYSTEM/res" "$SD/.system/res"
printf 'preview\nlocal\n' > "$SD/.system/version.txt"
mkdir -p "$SD/.userdata/macos/logs"; : > "$SD/.userdata/macos/enable-anim-log" # frame-time log: logs/anim.txt

game() { # game <folder> <file>...
	dir="$SD/Roms/$1"; shift
	mkdir -p "$dir"
	for f in "$@"; do : > "$dir/$f"; done
}
game "01) Game Boy (GB)" "Tetris (World).gb" "Link's Awakening (USA).gb" "Kirby's Dream Land (USA).gb" "Super Mario Land (World).gb" "Metroid II - Return of Samus (World).gb"
game "02) Game Boy Color (GBC)" "Pokemon Crystal (USA).gbc" "Wario Land 3 (World).gbc" "Shantae (USA).gbc"
game "03) Game Boy Advance (GBA)" "Advance Wars (USA).gba" "Golden Sun (USA, Europe).gba" "Metroid Fusion (USA).gba" "Minish Cap (USA).gba" "Castlevania - Aria of Sorrow (USA).gba" "Fire Emblem (USA).gba" "Mother 3 (Japan) [T-En].gba" "Kuru Kuru Kururin (Europe).gba" "Mega Man Zero (USA).gba" "Ninja Five-O (USA).gba"
game "05) Nintendo Entertainment System (FC)" "Super Mario Bros. 3 (USA).nes" "Mega Man 2 (USA).nes" "Kirby's Adventure (USA).nes"
game "06) Super Nintendo Entertainment System (SFC)" "Super Metroid (USA).sfc" "Chrono Trigger (USA).sfc" "Tornekos Great Adventure (English Addendum v2.4)[DQ].sfc" "EarthBound (USA).sfc"
game "10) Sega Game Gear (GG)" "Sonic Chaos (USA).gg" "Shinobi II (USA).gg"
game "11) Sega Genesis (MD)" "Sonic the Hedgehog 2 (World).md" "Streets of Rage 2 (USA).md" "Gunstar Heroes (USA).md"
game "12) TurboGrafx-16 (PCE)" "Bonk's Adventure (USA).pce"
game "14) Neo Geo Pocket Color (NGPC)" "SNK vs. Capcom - Match of the Millennium (World).ngc"
mkdir -p "$SD/Roms/15) Sony PlayStation (PS)/Azure Dreams (USA)"
: > "$SD/Roms/15) Sony PlayStation (PS)/Azure Dreams (USA)/Azure Dreams (USA).bin"
printf 'FILE "Azure Dreams (USA).bin" BINARY\n' > "$SD/Roms/15) Sony PlayStation (PS)/Azure Dreams (USA)/Azure Dreams (USA).cue"
game "15) Sony PlayStation (PS)" "Castlevania - Symphony of the Night (USA).chd" "Vagrant Story (USA).chd"
for d in "$SD/Roms"/*; do
	tag=$(basename "$d" | sed 's/.*(\(.*\))$/\1/')
	mkdir -p "$SD/.system/macos/paks/Emus/$tag.pak"
	: > "$SD/.system/macos/paks/Emus/$tag.pak/launch.sh"
done
for t in Clock Files Input LogoTweak; do mkdir -p "$SD/Tools/macos/$t.pak"; : > "$SD/Tools/macos/$t.pak/launch.sh"; done
printf '/Roms/15) Sony PlayStation (PS)/Azure Dreams (USA)/Azure Dreams (USA).cue\tAzure Dreams\n/Roms/06) Super Nintendo Entertainment System (SFC)/Tornekos Great Adventure (English Addendum v2.4)[DQ].sfc\tTornekos Great Adventure\n/Roms/03) Game Boy Advance (GBA)/Golden Sun (USA, Europe).gba\tGolden Sun\n' > "$SD/.userdata/shared/.minui/recent.txt"

# --- build ------------------------------------------------------------------
mkdir -p "$(dirname "$BIN")"
cd "$ROOT/workspace/all/minui"
cc minui.c ../common/scaler.c ../common/utils.c ../common/api.c ../../macos/platform/platform.c \
	-o "$BIN" -I. -I../common/ -I../../macos/platform/ -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -L/opt/homebrew/lib \
	-DPLATFORM=\"macos\" -DUSE_SDL2 -DSDCARD_PATH=\"$SD\" -O2 -std=gnu99 -ldl \
	-lSDL2 -lSDL2_image -lSDL2_ttf -lpthread -lm -lz -fno-common \
	-Wno-tautological-constant-out-of-range-compare -Wno-asm-operand-widths -Wno-deprecated-declarations

# --- run --------------------------------------------------------------------
if [ "$1" = "record" ]; then
	OUT=${2:-"$ROOT/build/preview-frames"}
	rm -rf "$OUT"; mkdir -p "$OUT"
	# frame:key[+hold frames]: browse the main list, open GBA, scroll through it, back out, open Recently Played
	MINUI_SCRIPT=${MINUI_SCRIPT:-"60:down 85:down 110:down 135:down 160:up 190:a 230:down+150 420:up 450:up 490:b 530:up 555:up 580:up 605:up 635:a 690:down 720:down 780:quit"}
	MINUI_RECORD="$OUT" MINUI_SCRIPT="$MINUI_SCRIPT" "$BIN" >/dev/null 2>&1 || true
	echo "$(ls "$OUT" | wc -l | tr -d ' ') frames -> $OUT"
else
	exec "$BIN"
fi
