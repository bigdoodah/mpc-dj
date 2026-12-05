#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
CFLAGS=(-std=c11 -O1 -g -Wall -Wextra -Werror -Itests)
CFILES=(native/engine.c native/browser.c)
gcc "${CFLAGS[@]}" "${CFILES[@]}" tests/test_engine.c -lm -pthread -o "$TMP/test_engine"
python3 tests/make_test_tones.py "$TMP/fixtures"
"$TMP/test_engine" "$TMP/fixtures"
mkdir -p "$TMP/sandbox/Subfolder"
cp "$TMP/fixtures/1.wav" "$TMP/sandbox/Subfolder/new.wav"
cp "$TMP/fixtures/2.wav" "$TMP/sandbox/z.wav"
gcc "${CFLAGS[@]}" "${CFILES[@]}" tests/test_key37_controls.c -lm -pthread -o "$TMP/test_key37_controls"
"$TMP/test_key37_controls" "$TMP/fixtures"
mkdir -p "$TMP/empty"
gcc "${CFLAGS[@]}" "${CFILES[@]}" tests/test_scratch_regressions.c -lm -pthread -o "$TMP/test_scratch_regressions"
"$TMP/test_scratch_regressions" "$TMP/fixtures" "$TMP/empty"
gcc "${CFLAGS[@]}" "${CFILES[@]}" tests/test_browser.c -lm -pthread -o "$TMP/test_browser"
"$TMP/test_browser" "$TMP/sandbox"
mkdir -p "$TMP/import-root"/{data/UserData/Crate,nvme,media,samples,banks}
touch "$TMP/import-root"/{data/UserData/Crate/skip.wav,nvme/live.wav,media/usb.wav}
ln -s nvme "$TMP/import-root/storage"
ln -s ../data/UserData "$TMP/import-root/media/az01-internal"
ln -s ../../media "$TMP/import-root/data/UserData/Outside"
gcc "${CFLAGS[@]}" "-DVS_TEST_STORAGE_PREFIX=\"$TMP/import-root\"" native/browser.c tests/test_internal_storage.c -pthread -o "$TMP/test_internal_storage"
VS_BANK_ROOT="$TMP/import-root/banks" "$TMP/test_internal_storage" "$TMP/import-root"
gcc "${CFLAGS[@]}" "${CFILES[@]}" tests/test_midi_banks.c -lm -pthread -o "$TMP/test_midi_banks"
mkdir -p "$TMP/state/samples" "$TMP/state/banks"
cp "$TMP/fixtures/1.wav" "$TMP/fixtures/2.wav" "$TMP/state/samples/"
"$TMP/test_midi_banks" "$TMP/state/samples" "$TMP/state/banks"
python3 native/generate_param_table.py
mkdir -p native/build/samples
cp "$TMP/fixtures/1.wav" "$TMP/fixtures/2.wav" native/build/samples/
gcc -std=c11 -O2 -Wall -Wextra -Werror -fPIC -shared -D_GNU_SOURCE -DVS_ENABLE_FFMPEG -DVS_RAW_EXPERIMENT \
   -Inative -Itests native/engine.c native/browser.c native/vst2_arm64_bridge.c native/raw_touch.c native/scratch_midi.c \
   -lm -pthread -ldl -o native/build/vinyl_scratch_g2-linux-test.so
gcc "${CFLAGS[@]}" tests/test_vst2_state.c -ldl -lm -o "$TMP/test_vst2_state"
"$TMP/test_vst2_state" "$(pwd)/native/build/vinyl_scratch_g2-linux-test.so"
gcc "${CFLAGS[@]}" tests/test_vst2_ui_notifications.c -ldl -lm -pthread -o "$TMP/test_vst2_ui_notifications"
"$TMP/test_vst2_ui_notifications" "$(pwd)/native/build/vinyl_scratch_g2-linux-test.so"
gcc "${CFLAGS[@]}" tests/test_vst2_action_ack.c -ldl -lm -o "$TMP/test_vst2_action_ack"
"$TMP/test_vst2_action_ack" "$(pwd)/native/build/vinyl_scratch_g2-linux-test.so"
python3 tests/test_audio_import.py
python3 tests/test_direct_formats.py
VS_TEST_SAMPLE_SOURCE="$TMP/fixtures/1.wav" python3 tests/test_bundled_decoder.py
gcc "${CFLAGS[@]}" "${CFILES[@]}" tests/test_wave_platter.c -lm -pthread -o "$TMP/test_wave_platter"
"$TMP/test_wave_platter" "$TMP/fixtures"
gcc "${CFLAGS[@]}" "${CFILES[@]}" tests/test_vinyl_physics.c -lm -pthread -o "$TMP/test_vinyl_physics"
"$TMP/test_vinyl_physics" "$TMP/fixtures"
gcc "${CFLAGS[@]}" tests/test_performance_vst2.c -ldl -lm -pthread -o "$TMP/test_performance_vst2"
"$TMP/test_performance_vst2" "$(pwd)/native/build/vinyl_scratch_g2-linux-test.so"
python3 tests/test_performance_skin.py
gcc "${CFLAGS[@]}" "${CFILES[@]}" tests/test_hybrid_cue.c -lm -pthread -o "$TMP/test_hybrid_cue"
"$TMP/test_hybrid_cue" "$TMP/fixtures"
gcc "${CFLAGS[@]}" "${CFILES[@]}" tests/test_fast_browser.c -lm -pthread -o "$TMP/test_fast_browser"
"$TMP/test_fast_browser" "$TMP/sandbox" "$TMP/state/banks"
gcc "${CFLAGS[@]}" tests/test_vst2_legacy_state.c -ldl -o "$TMP/test_vst2_legacy_state"
"$TMP/test_vst2_legacy_state" "$(pwd)/native/build/vinyl_scratch_g2-linux-test.so"
gcc "${CFLAGS[@]}" "${CFILES[@]}" tests/test_hold_patterns_modwheel.c -lm -pthread -o "$TMP/test_hold_patterns_modwheel"
"$TMP/test_hold_patterns_modwheel" "$TMP/fixtures"
python3 tests/test_hold_skin.py
gcc "${CFLAGS[@]}" tests/test_pattern_loop_vst2.c -ldl -lm -pthread -o "$TMP/test_pattern_loop_vst2"
"$TMP/test_pattern_loop_vst2" "$(pwd)/native/build/vinyl_scratch_g2-linux-test.so"
echo "VST2 one-shots, mod wheel, hybrid cue, browser, state, import and performance tests passed."
gcc "${CFLAGS[@]}" tests/test_touch_pattern_host_echo.c -ldl -lm -pthread -o "$TMP/test_touch_pattern_host_echo"
"$TMP/test_touch_pattern_host_echo" "$(pwd)/native/build/vinyl_scratch_g2-linux-test.so"

# Bank A starts with the Key 37 G2 Notes C0 major map, before any MIDI Learn.
gcc "${CFLAGS[@]}" "${CFILES[@]}" tests/test_bank_a_16.c -lm -pthread -o "$TMP/test_bank_a_16"
"$TMP/test_bank_a_16" "$TMP/fixtures"

# New Bank A capture / duplicate notes / project recall regression.
gcc "${CFLAGS[@]}" "${CFILES[@]}" tests/test_bank_a_learn.c -lm -pthread -o "$TMP/test_bank_a_learn"
"$TMP/test_bank_a_learn" "$TMP/fixtures"
gcc "${CFLAGS[@]}" tests/test_vst2_midi_learn.c -ldl -lm -pthread -o "$TMP/test_vst2_midi_learn"
"$TMP/test_vst2_midi_learn" "$(pwd)/native/build/vinyl_scratch_g2-linux-test.so"
python3 tests/test_midi_learn_skin.py

# v0.3.4 Bank A physical A14 momentary CUT (audio output, MIDI and project restore).
gcc "${CFLAGS[@]}" "${CFILES[@]}" tests/test_cut_pad.c -lm -pthread -o "$TMP/test_cut_pad"
"$TMP/test_cut_pad" "$TMP/fixtures"

# v0.3.5 dedicated CUT learn and MIDI diagnostic tests
gcc "${CFLAGS[@]}" "${CFILES[@]}" tests/test_cut_midi_learn.c -lm -pthread -o "$TMP/test_cut_midi_learn"
"$TMP/test_cut_midi_learn" "$TMP/fixtures"
gcc "${CFLAGS[@]}" tests/test_vst2_cut_midi_learn.c -ldl -lm -pthread -o "$TMP/test_vst2_cut_midi_learn"
"$TMP/test_vst2_cut_midi_learn" "$(pwd)/native/build/vinyl_scratch_g2-linux-test.so"


# SC1000 voice parity and angular adapter
gcc "${CFLAGS[@]}" "${CFILES[@]}" tests/reference/ScratchCore.c tests/test_sc1000_core.c -lm -pthread -o "$TMP/test_sc1000_core"
"$TMP/test_sc1000_core" "$TMP/fixtures"
gcc "${CFLAGS[@]}" "${CFILES[@]}" tests/test_sc1000_release.c -lm -pthread -o "$TMP/test_sc1000_release"
"$TMP/test_sc1000_release" "$TMP/fixtures"

gcc "${CFLAGS[@]}" "${CFILES[@]}" tests/test_sc1000_momentum.c -lm -pthread -o "$TMP/test_sc1000_momentum"
"$TMP/test_sc1000_momentum" "$TMP/fixtures"

gcc "${CFLAGS[@]}" -Inative "${CFILES[@]}" native/raw_touch.c tests/test_raw_touch.c -lm -pthread -o "$TMP/test_raw_touch"
"$TMP/test_raw_touch" "$TMP/fixtures"

gcc "${CFLAGS[@]}" -Inative tests/test_scratch_automation_vst2.c -ldl -lm -o "$TMP/test_scratch_automation_vst2"
"$TMP/test_scratch_automation_vst2" "$(pwd)/native/build/vinyl_scratch_g2-linux-test.so"

gcc "${CFLAGS[@]}" -Inative tests/test_phrase_vst2.c -ldl -lm -o "$TMP/test_phrase_vst2"
"$TMP/test_phrase_vst2" "$(pwd)/native/build/vinyl_scratch_g2-linux-test.so"
