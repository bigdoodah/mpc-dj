#!/usr/bin/env bash
set -euo pipefail
[[ $# == 1 ]] || { echo "Usage: $0 /path/to/MPC-DJ-1.0.0-source.zip"; exit 2; }
V1="$(realpath "$1")"
cd "$(dirname "$0")/.."
./tests/run_all.sh
T="$(mktemp -d)"
trap 'rm -rf "$T"' EXIT
mkdir -p "$T"/{new/samples,old/samples,fake,source}
unzip -q "$V1" -d "$T/source"
old="$T/source/MPC-DJ-source"
python3 tests/test_dj_skin.py "$old"
python3 tests/make_test_tones.py "$T/new/samples"
cp "$T/new/samples/"*.wav "$T/old/samples/"
cp native/build/vinyl_scratch_g2-linux-test.so "$T/new/mpc-dj.so"
std=(-D_GNU_SOURCE -std=c11 -Wall -Wextra -Werror -O2 -fPIC)
(cd "$old" && gcc "${std[@]}" -Inative -Itests -DVS_ENABLE_FFMPEG -DVS_RAW_EXPERIMENT -shared \
 native/{engine,browser,vst2_arm64_bridge,raw_touch,scratch_midi}.c -lm -pthread -ldl -o "$T/old/mpc-dj.so")
gcc -std=c11 -Wall -Wextra -Werror tests/test_dj_mapping.c -lm -o "$T/test-map"
gcc -shared -fPIC tests/fake_scratch_alsa.c -o "$T/fake/libasound.so.2"
"$T/test-map" "$T/profile.conf"
for test in test_touch_midi test_dj_vst2; do
 gcc -std=c11 -Wall -Wextra -Werror -Inative "tests/$test.c" -lm -ldl -o "$T/$test"
 args=("$T/new/mpc-dj.so" "$T/$test.log")
 if [[ "$test" == test_dj_vst2 ]]; then args+=("$T/old/mpc-dj.so"); fi
 LD_LIBRARY_PATH="$T/fake" VS_TEST_MIDI_CAPTURE="$T/$test.log" "$T/$test" "${args[@]}"
done
echo "All release tests passed."
