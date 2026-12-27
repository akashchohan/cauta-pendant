#!/bin/bash
# Build the pendant's program and put it on the board (macOS). Needs the Arduino IDE with the boards "esp32" by Espressif, 4.0.0.
#   ./flash.sh build     only build, no board needed
#   ./flash.sh           build, find the board, keep a copy of what was on it (once), write
set -euo pipefail
cd "$(dirname "$0")"
A=${ARDUINO_CLI:-"/Applications/Arduino IDE.app/Contents/Resources/app/lib/backend/resources/arduino-cli"}
T=${ESPTOOL:-$(ls "$HOME"/Library/Arduino15/packages/esp32/tools/esptool_py/*/esptool | tail -1)}
BOARD=esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,FlashMode=dio,PartitionScheme=app3M_fat9M_16MB,PSRAM=opi
build=$HOME/Library/Caches/Cauta/pendant
libs=${PENDANT_LIBS:-$HOME/esp/cauta-libs/sdk} # Espressif's libraries built with sleep, see ../library/. Without them it works too, but the battery is empty much sooner
if [ -f "$libs/sdkconfig" ]; then own=(--build-property "compiler.sdk.path=$libs"); else own=(); echo "Without the libraries that can sleep (../library/build.sh makes them)"; fi
echo "Building"
"$A" compile --warnings default --fqbn $BOARD --build-property "compiler.cpp.extra_flags=-O3 -fno-math-errno -fno-trapping-math -fno-signed-zeros -ffinite-math-only" ${own[@]+"${own[@]}"} --build-path "$build" . 2>&1 | grep -E "error|warning: |program storage|dynamic memory" | grep -v "/packages/" || true
[ -f "$build/pendant.ino.merged.bin" ] && [ "$build/pendant.ino.merged.bin" -nt pendant.ino ] || { echo "It did not build"; exit 1; }
[ "${1:-}" = "build" ] && exit
port=${1:-$(python3 try_board.py find)}
[ -n "$port" ] || { echo "No pendant found. Connect it with a cable that carries data. Still nothing: hold BOOT while you plug it in."; exit 1; }
busy=$HOME/Library/Caches/Cauta/ear.busy; mkdir -p "$(dirname "$busy")"
(while :; do touch "$busy"; sleep 20; done) >/dev/null 2>&1 & keep=$!; disown # other programs let go of the cable
trap 'kill $keep 2>/dev/null; rm -f "$busy"' EXIT
sleep 1
size=$("$T" --port "$port" flash-id 2>&1) || { echo "$size" | tail -3; echo "The board does not answer. Hold BOOT while you plug it in, then try again."; exit 1; }
[[ $size == *16MB* ]] || { echo "The board on $port is not a pendant (it has no 16 MB). Nothing was written."; exit 1; }
first="$HOME/Library/Application Support/Cauta/pendant-as-it-came.bin"
if [ ! -f "$first" ]; then
  echo "Keeping a copy of the program it came with (about 5 minutes, only this once)"
  mkdir -p "$(dirname "$first")"; sleep 3
  touch "$first.part" # an earlier try goes on where it stopped
  for n in $(seq $(($(stat -f %z "$first.part") / 0x40000)) 63); do # in small pieces: a long read over this cable breaks off
    for try in 1 2 3 4 5 6; do
      slower=$([ $((try % 2)) = 0 ] && echo --no-stub || true) # some contents break the quick way of reading, always at the same place
      "$T" --port "$port" $slower read-flash $((n * 0x40000)) 0x40000 "$first.piece" >/dev/null 2>&1 && break
      [ $try = 6 ] && { echo "The board stopped answering while its program was copied. Nothing was written. Pull it out, plug it in and try again."; exit 1; }
      sleep 3
    done
    cat "$first.piece" >> "$first.part"
  done
  rm -f "$first.piece"
  [ "$(stat -f %z "$first.part")" = 16777216 ] || { echo "The copy is not whole. Nothing was written."; exit 1; }
  mv "$first.part" "$first"
fi
figure=../build/figures.all # their movements, beside the program (partitions.csv): python3 ../figure/pack.py draws them (once, some minutes, needs a Mac)
if [ -f "$figure" ]; then
  # they begin with a check over all of them: the same beginning means they are there already
  rm -f "$build/there.bin"; sleep 3; "$T" --port "$port" read-flash 0x310000 0x1000 "$build/there.bin" >/dev/null 2>&1 || true
  if [ "$(head -c 12 "$figure" | xxd -p)" != "$(head -c 12 "$build/there.bin" 2>/dev/null | xxd -p)" ]; then echo "Writing their movements, $(($(stat -f %z "$figure") / 1000000)) MB"; sleep 3; "$T" --port "$port" write-flash 0x310000 "$figure" 2>&1 | grep -E "Wrote|verified|rror" || { echo "The movements were not written"; exit 1; }; fi
else echo "Without the figures: ../build/figures.all is not there, so the old faces are shown"; fi
sleep 3 # it starts again after each step
echo "Writing to $port"
"$A" upload --fqbn $BOARD --input-dir "$build" --port "$port" | tail -1
