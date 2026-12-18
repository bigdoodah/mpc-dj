#!/bin/bash
set -eu
mkdir -p ../checks
d=$(mktemp -d "$PWD/../checks/test-XXXXXX")
python3 tests/make_test_tones.py "$d/samples"
flags=(-std=c11 -O2 -Itests -Inative -D_GNU_SOURCE -DVS_ENABLE_FFMPEG -DVS_RAW_EXPERIMENT)
if [ "${1:-}" = arm ];then
  zig=${ZIG:-zig}
  "$zig" cc -target aarch64-linux-gnu.2.17 "${flags[@]}" tests/test_five.c -lm -ldl -o "$d/verify"
  cp native/build/sc1000/vinyl_scratch_g2_sc1000_raw-arm64.so "$d/plugin.so"
  "${QEMU:-qemu-aarch64}" -L "${SYSROOT:-/usr/aarch64-linux-gnu}" "$d/verify" "$d/plugin.so"
else
  gcc "${flags[@]}" tests/test_five.c -lm -ldl -o "$d/verify"
  gcc "${flags[@]}" -Wall -Wextra -Werror -fPIC -shared native/{engine,browser,vst2_arm64_bridge,raw_touch,scratch_midi}.c -lm -ldl -pthread -o "$d/plugin.so"
  "$d/verify" "$d/plugin.so"
fi
python3 - "$d" <<'PY'
from pathlib import Path
import sys,wave
p=Path(sys.argv[1])/"samples"
with wave.open(str(p/'Cut-0001.wav')) as w:
 print(w.getparams())
 assert w.getnchannels()==2 and w.getsampwidth()==3 and w.getframerate()==48000
 assert w.getnframes()==round(48000*240/85)
PY
