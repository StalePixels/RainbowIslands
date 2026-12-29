#!/bin/sh
# look.sh NAME SECONDS "KEYS" "SNAP TIMES" [debug]: runs the game on the Next in the
# emulator, from the SD card. look.lua explains KEYS and its other variables. Prints the
# folder with the log and the pictures.
#   RAINBOW_BEFORE  a line of NextBASIC that runs before the game, such as the one for 60 Hz
#   RAINBOW_NO_DISK=1   the player's file is not there; RAINBOW_NET=1   with the network, at real speed
: "${PINESY_HARNESS:?the folder of pinesy-harness}" "${PINESY_HARNESS_IMAGES:?a folder for copies of the SD card}"
here=$(cd "$(dirname "$0")" && pwd); root=$(cd "$here/../.." && pwd)
build=$root/build/${5:-release}; out=$root/build/test/look; mkdir -p "$out"
cp "$root/original/Rainbow Islands.dsk" "$out/disk.dsk" || exit 1
{
echo "put $build/RainbowIslands.nex /rainbow/RainbowIslands.nex"
[ "$RAINBOW_NO_DISK" ] || echo "put $out/disk.dsk /rainbow/disk.dsk"
echo 'autostart .cd "/rainbow"'
[ "$RAINBOW_NO_DISK" ] || echo 'autostart .mv disk.dsk "Rainbow Islands.dsk"'
[ "$RAINBOW_BEFORE" ] && echo "autostart $RAINBOW_BEFORE"
echo 'autostart .nexload RainbowIslands.nex'
[ "$RAINBOW_NET" ] || printf 'no-network\nmame -nothrottle\n'
echo "seconds $2"
echo "timeout ${RAINBOW_TIMEOUT:-100}"
[ "$4" ] && echo "snap $4"
} > "$out/$1.scn"
RAINBOW_MAP=$build/tmp/RainbowIslands.map RAINBOW_KEYS=$3 RAINBOW_LOG=$out/$1.log \
PINESY_HARNESS_PROBE=$here/look.lua PINESY_HARNESS_RUNS=$out \
python3 "$PINESY_HARNESS/run.py" "$out/$1.scn" > "$out/$1.out" 2>&1
image=$(readlink "$out/$1/latest/sd.img") && [ -f "$image" ] && rm "$image"
echo "$out/$1/latest"
