#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
t=$(mktemp -d)
trap 'rm -rf "$t"' EXIT
mkdir -p "$t/samples"
python3 tests/make_test_tones.py "$t/samples"
python3 native/generate_param_table.py
flags=(-std=c11 -O2 -Wall -Wextra -Werror -Itests -Inative)
gcc "${flags[@]}" -D_GNU_SOURCE -DVS_ENABLE_FFMPEG -DVS_RAW_EXPERIMENT -fPIC -shared native/{engine,browser,vst2_arm64_bridge,raw_touch,scratch_midi}.c -lm -pthread -ldl -o "$t/test.so"
gcc -shared -fPIC tests/fake_scratch_alsa.c -o "$t/libasound.so.2"
for s in test_touch_midi test_pads137 test_battle;do
 gcc "${flags[@]}" tests/$s.c -ldl -lm -o "$t/$s"
 LD_LIBRARY_PATH="$t" VS_TEST_MIDI_CAPTURE="$t/log" "$t/$s" "$t/test.so" "$t/log"
done
rm -f "$t/samples/.mpc-dj-pads-v1"
for s in test_banks_cd test_bank_b test_bank_a_learn test_cut_pad;do
 gcc "${flags[@]}" native/{engine,browser}.c tests/$s.c -pthread -lm -o "$t/$s"
 "$t/$s" "$t/samples"
done
for s in test_vst2_state test_vst2_ui_notifications test_vst2_action_ack;do
 gcc "${flags[@]}" tests/$s.c -pthread -lm -ldl -o "$t/$s"
 "$t/$s" "$t/test.so"
done
gcc "${flags[@]}" -D_GNU_SOURCE -DVS_ENABLE_FFMPEG -DVS_RAW_EXPERIMENT tests/test_fader_display.c native/{engine,browser,raw_touch,scratch_midi}.c -lm -pthread -ldl -o "$t/fader"
"$t/fader"
for s in test_fader_stress test_touch_slice test_platter_pressure;do
 gcc "${flags[@]}" -D_GNU_SOURCE -DVS_ENABLE_FFMPEG -DVS_RAW_EXPERIMENT tests/$s.c native/{engine,browser,raw_touch,scratch_midi}.c -lm -pthread -ldl -o "$t/$s"
 "$t/$s"
done
