#!/bin/sh
# original.sh LOG LEVEL PASSES: one run of the original in MAME's 48K Spectrum.
# PINESY is the emulator, PHEENIX_ROMS the folder of its ROM sets.
: "${PINESY:=/Applications/Pinesy.app/Contents/MacOS/Pinesy}"
: "${PHEENIX_ROMS:?the folder that has the spectrum ROM set of MAME}"
here=$(cd "$(dirname "$0")" && pwd); mkdir -p "$here/../../build/test"
w=$(mktemp -d "$here/../../build/test/run.XXXXXX")
PHEENIX_LOG=$1 PHEENIX_LEVEL=$2 PHEENIX_PASSES=$3 PHEENIX_TAP="$here/../../original/Pheenix.tap" SDL_VIDEODRIVER=dummy \
timeout -k 5 "${PHEENIX_TIME:-60}" "$PINESY" -- spectrum -rompath "$PHEENIX_ROMS" -video none -sound none -nothrottle \
 -skip_gameinfo -noplugins -autoboot_script "$here/original.lua" -autoboot_delay 0 -seconds_to_run 200 -cfg_directory "$w" -nvram_directory "$w" \
 -snapshot_directory "${PHEENIX_SNAPDIR:-$w}" > "$w/out" 2>&1
grep -v '^Average' "$w/out" | tail -3; rm -r "$w"
