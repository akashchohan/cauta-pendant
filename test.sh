#!/bin/bash
# Every test that needs no board, on a Mac with the Xcode command line tools. The pictures of all screens land in build/screens.
cd "$(dirname "$0")" && mkdir -p build/screens || exit 1
C="clang++ -std=c++17 -O1 -Wall -fsanitize=address,undefined"
look() { # four parts side by side; a picture that was only changed must be the same as one drawn anew
  $C -o build/look pendant/test/look.cpp -lz || return 1
  local all=() bad=0 p; rm -f build/screens/*.sums
  mkdir -p build/old; rm -f build/old/*.sums # once with the figure, if its pictures are there (python3 figure/pack.py), and once without: then the old face is on the glass
  [ -f build/figures.all ] && export FIGURE=build/figures.all || echo "without the figure: its pictures are not there"
  for p in monkey42 monkey43 sways; do PART=$p build/look build/screens > build/look-$p.txt 2>&1 & all+=($!); done
  for p in screens asis anew; do PART=$p build/look build/screens > build/look-$p.txt 2>&1 & all+=($!); FIGURE= PART=$p build/look build/old > build/old-$p.txt 2>&1 & all+=($!); done
  for p in "${all[@]}"; do wait $p || bad=1; done
  for p in screens old; do cmp build/$p/asis.sums build/$p/anew.sums || { echo "pictures that were only changed differ from those drawn anew ($p, 8 bytes each)"; bad=1; }; done
  PART=bench build/look build/screens > build/look-bench.txt 2>&1 || bad=1 # alone, so that its times mean something
  tail -qn 1 build/look-screens.txt build/old-screens.txt build/look-asis.txt build/old-asis.txt build/look-monkey42.txt build/look-monkey43.txt build/look-sways.txt build/look-bench.txt; return $bad
}
mouse() { $C -o build/mouse pendant/test/mouse.cpp && build/mouse pendant/test/touches.txt; }
sound() { # packed and unpacked again it must sound the same; the day's recorder opens for a humming voice, not for a hiss
  $C -o build/pack pendant/test/pack.cpp && $C -o build/day pendant/test/day.cpp && python3 - <<'E'
import array, math, os, random, subprocess
os.chdir("build"); random.seed(1)
hum = array.array("h", (int(sum(4000 / k * math.sin(k * 6.2832 * 140 * i / 16000) for k in range(1, 9)) * (.5 + .5 * math.sin(i / 1500))) for i in range(16000 * 6)))
hiss = array.array("h", (int(random.gauss(0, 60)) for _ in range(16000 * 20)))
open("in.pcm", "wb").write(hum); subprocess.run(["./pack", "pack", "in.pcm", "a"], check=True); subprocess.run(["./pack", "unpack", "a", "b"], check=True)
back = array.array("h", open("b", "rb").read()); off = math.sqrt(sum((x - y) ** 2 for x, y in zip(hum, back)) / len(back)); loud = math.sqrt(sum(x * x for x in hum) / len(hum))
kept = []
for sound in (hiss, hiss + hum + hiss):
    open("in.pcm", "wb").write(sound); subprocess.run(["./day", "in.pcm", "c"], check=True, capture_output=True); kept.append(os.path.getsize("c") // 165 / 50)
print(f"sound: {20 * math.log10(loud / off):.0f} dB clean after packing; kept {kept[0]:.1f} s of 20 s hiss, {kept[1]:.1f} s around 6 s of voice")
def spoken(volume, low, high): # two tones together, as loud as a loud voice: how much of each comes out, and what is new
    at = [i / 16000 for i in range(16000)]; open("in.pcm", "wb").write(array.array("h", (int(9000 * math.sin(6.28318530718 * low * t) + 9000 * math.sin(6.28318530718 * high * t)) for t in at))); subprocess.run(["./pack", str(volume), "in.pcm", "c"], check=True)
    out = array.array("h", open("c", "rb").read())[8000:16000]; n = len(out); part = lambda f: 2 / n * math.hypot(sum(v * math.sin(6.28318530718 * f * i / 16000) for i, v in enumerate(out)), sum(v * math.cos(6.28318530718 * f * i / 16000) for i, v in enumerate(out)))
    a, b = part(low), part(high); return a, b, max(map(abs, out)), 20 * math.log10(math.sqrt(sum(v * v for v in out) / n * 2 / (a * a + b * b)) or 1)
rumble, voice, most, _ = spoken(60, 60, 1000); assert rumble < 1000 and 8700 < voice < 9300, (rumble, voice)
_, _, most, new = spoken(82, 400, 1000); assert most <= 29001 and new < .05, (most, new); print(f"loudspeaker: 60 Hz {20 * math.log10(rumble / 9000):.0f} dB, 1000 Hz as it was; at full volume no peak above {most}")
assert loud > 10 * off and kept[0] < 1 and 5.5 < kept[1] < 12
E
}
slumber() { $C -o build/slumber pendant/test/slumber.cpp && build/slumber; }
look & a=$!; mouse & b=$!; sound & c=$!; slumber & d=$!
wait $a; x=$?; wait $b; y=$?; wait $c; z=$?; wait $d; s=$?
[ $((x + y + z + s)) = 0 ] && echo "All good" || { echo "Something is wrong (screens $x, mouse $y, sound $z, slumber $s)"; exit 1; }
