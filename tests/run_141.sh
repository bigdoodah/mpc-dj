#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
t=$(mktemp -d)
trap 'rm -rf "$t"' EXIT
root="$t/import-root"
mkdir -p "$root"/{samples,banks,nvme,media,data/UserData/Crate} "$t/sandbox/Subfolder"
python3 tests/make_test_tones.py "$t/fixtures"
for f in data/UserData/Crate/skip.wav nvme/live.wav media/usb.wav;do cp "$t/fixtures/1.wav" "$root/$f"; done
ln -s nvme "$root/storage"
ln -s ../data/UserData "$root/media/az01-internal"
ln -s ../../nvme "$root/data/UserData/outside"
flags=(-std=c11 -O2 -Wall -Wextra -Werror -Itests -Inative)
gcc "${flags[@]}" "-DVS_TEST_STORAGE_PREFIX=\"$root\"" native/browser.c tests/test_internal_storage.c -pthread -o "$t/internal"
VS_BANK_ROOT="$root/banks" "$t/internal" "$root"
cp "$t/fixtures/1.wav" "$t/sandbox/Subfolder/new.wav"
cp "$t/fixtures/2.wav" "$t/sandbox/z.wav"
for name in test_browser test_fast_browser; do
 gcc "${flags[@]}" native/{engine,browser}.c tests/$name.c -lm -pthread -o "$t/$name"
 mkdir -p "$t/$name-banks"
 args=("$t/sandbox")
 if [[ $name == test_fast_browser ]]; then args+=("$t/$name-banks"); fi
 VS_BANK_ROOT="$t/$name-banks" "$t/$name" "${args[@]}"
done
mkdir -p "$t/vst"/{samples,nvme,storage,banks}
cp "$t/fixtures/1.wav" "$t/vst/storage/key.wav"
cp "$t/fixtures/2.wav" "$t/vst/nvme/live.wav"
gcc "${flags[@]}" "-DVS_TEST_STORAGE_PREFIX=\"$t/vst\"" -D_GNU_SOURCE -DVS_ENABLE_FFMPEG -DVS_RAW_EXPERIMENT -fPIC -shared native/{engine,browser,vst2_arm64_bridge,raw_touch,scratch_midi}.c -lm -pthread -ldl -o "$t/vst/import.so"
gcc "${flags[@]}" tests/test_import_vst.c -ldl -lm -o "$t/vst/test"
VS_BANK_ROOT="$t/vst/banks" "$t/vst/test" "$t/vst/import.so"
bash tests/run_140.sh
