#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
python3 tests/make_test_tones.py "$d/samples"
if [[ ${1:-} == arm ]];then
  c=("${ZIG:-zig}" cc -target aarch64-linux-gnu.2.17)
  run=("${QEMU:-qemu-aarch64}" -L "${SYSROOT:-/usr/aarch64-linux-gnu}")
else
  c=(gcc)
  run=(env)
fi
flags=(-std=c11 -O2 -D_GNU_SOURCE -Itests -Inative)
"${c[@]}" "${flags[@]}" tests/test_strip_auto_range.c -lm -o "$d/range-test"
"${run[@]}" "$d/range-test"
"${c[@]}" "${flags[@]}" -DVS_ENABLE_FFMPEG -DVS_RAW_EXPERIMENT -fPIC -shared \
  native/{engine,browser,vst2_arm64_bridge,raw_touch,scratch_midi}.c -lm -ldl -pthread -o "$d/plugin.so"
"${c[@]}" "${flags[@]}" tests/test_strip_auto_vst.c -lm -ldl -o "$d/vst-test"
"${run[@]}" "$d/vst-test" "$d/plugin.so"
