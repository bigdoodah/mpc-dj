#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
d=$(mktemp -d); trap 'rm -rf "$d"' EXIT
python3 tests/make_test_tones.py "$d/samples"
gcc -std=c11 -O2 -D_GNU_SOURCE -DVS_ENABLE_FFMPEG -DVS_RAW_EXPERIMENT -Itests -Inative -fPIC -shared native/{engine,browser,vst2_arm64_bridge,raw_touch,scratch_midi}.c -lm -ldl -pthread -o "$d/plugin.so"
gcc -O2 -shared -fPIC tests/fake_scratch_alsa.c -o "$d/libasound.so.2"
gcc -O2 -Itests -Inative tests/test_wave_touch.c -lm -ldl -o "$d/check"
env LD_LIBRARY_PATH="$d" VS_TEST_MIDI_CAPTURE="$d/capture" "$d/check" "$d/plugin.so" "$d/capture"
