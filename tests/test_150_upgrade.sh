#!/usr/bin/env bash
# Use the unmodified 1.5.0 ARM64 binary as a test fixture. All writes are in a fresh directory.
set -euo pipefail
old=$(realpath "${1:?Supply the path to MPC DJ 1.5.0 arm64.so}")
cd "$(dirname "$0")/.."
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
name=vinyl_scratch_g2_sc1000_raw-arm64.so
so="$d/VinylG2 - VST - MPC DJ/VST/$name"
mkdir -p "$(dirname "$so")/samples" "$d/banks"
python3 tests/make_test_tones.py "$(dirname "$so")/samples"
python3 - "$(dirname "$so")/samples" <<'PY'
from pathlib import Path
import math,struct,sys,wave
for i in range(1,9):
 with wave.open(str(Path(sys.argv[1])/f"cue{i}.wav"),"wb") as w:
  w.setparams((2,2,44100,0,'NONE','NONE'))
  w.writeframes(b''.join(struct.pack('<h',int(8000*math.sin(2*math.pi*(100+i*100)*k/44100)))*2 for k in range(44100))*3)
PY
"${ZIG:-zig}" cc -Itests -Inative -std=c11 -O2 -target aarch64-linux-gnu.2.17 tests/test_150_upgrade.c -ldl -lm -o "$d/test"
run=("${QEMU:-qemu-aarch64}" -L "${SYSROOT:-/usr/aarch64-linux-gnu}" -E VS_BANK_ROOT="$d/banks")
cp "$old" "$so"
(cd "$d"; "${run[@]}" ./test "$so" save)
cp "native/build/sc1000/$name" "$so"
(cd "$d"; "${run[@]}" ./test "$so" restore)
