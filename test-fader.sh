#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
python3 tests/make_test_tones.py "$d/samples"
if [[ ${1:-} == arm ]];then
 cc=("${ZIG:-zig}" cc -target aarch64-linux-gnu.2.17)
 run=("${QEMU:-qemu-aarch64}" -L "${SYSROOT:-/usr/aarch64-linux-gnu}" -E LD_LIBRARY_PATH="$d" -E VS_TEST_MIDI_CAPTURE="$d/capture")
 unzip -p dist/MPC-DJ-2.0.1-mpc-aarch64.zip "*/VST/vinyl_scratch_g2_sc1000_raw-arm64.so" >"$d/plugin.so"
else
 cc=(gcc)
 run=(env LD_LIBRARY_PATH="$d" VS_TEST_MIDI_CAPTURE="$d/capture")
 gcc -std=c11 -O2 -D_GNU_SOURCE -DVS_ENABLE_FFMPEG -DVS_RAW_EXPERIMENT -Itests -Inative -fPIC -shared native/{engine,browser,vst2_arm64_bridge,raw_touch,scratch_midi}.c -lm -ldl -pthread -o "$d/plugin.so"
fi
"${cc[@]}" -O2 -shared -fPIC tests/fake_scratch_alsa.c -o "$d/libasound.so.2"
"${cc[@]}" -O2 -Itests -Inative tests/test_independent_fader.c -lm -ldl -o "$d/check"
"${run[@]}" "$d/check" "$d/plugin.so" "$d/capture"
