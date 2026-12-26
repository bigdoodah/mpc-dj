#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
d=$(mktemp -d); trap 'rm -rf "$d"' EXIT
python3 tests/make_test_tones.py "$d/samples"
flags=(-std=c11 -O2 -D_GNU_SOURCE -Itests -Inative)
gcc "${flags[@]}" -DVS_ENABLE_FFMPEG -DVS_RAW_EXPERIMENT -fPIC -shared native/{engine,browser,vst2_arm64_bridge,raw_touch,scratch_midi}.c -lm -ldl -pthread -o "$d/plugin.so"
gcc "${flags[@]}" tests/test_precision_wave.c -lm -ldl -o "$d/test"
"$d/test" "$d/plugin.so"
