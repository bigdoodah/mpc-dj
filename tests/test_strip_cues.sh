#!/usr/bin/env bash
# Run native or ARM64 tests. To exercise an upgrade, append a build 2008 ARM64 .so path.
set -euo pipefail
old=
if [[ -n ${2:-} ]];then old=$(realpath "$2");fi
cd "$(dirname "$0")/.."
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
python3 tests/make_test_tones.py "$d/samples"
testso="$d/mpcdj.so"
if [[ ${1:-} == arm ]];then
 cc=("${ZIG:-zig}" cc -target aarch64-linux-gnu.2.17)
 run=("${QEMU:-qemu-aarch64}" -L "${SYSROOT:-/usr/aarch64-linux-gnu}")
 unzip -p dist/MPC-DJ-2.0.1-mpc-aarch64.zip '*/VST/*arm64.so' >"$d/current.so"
else
 cc=(gcc)
 run=(env)
 gcc -std=c11 -O2 -D_GNU_SOURCE -DVS_ENABLE_FFMPEG -DVS_RAW_EXPERIMENT -Itests -Inative -fPIC -shared native/{engine,browser,vst2_arm64_bridge,raw_touch,scratch_midi}.c -lm -ldl -pthread -o "$d/current.so"
fi
"${cc[@]}" -O2 -std=c11 -Itests -Inative tests/test_strip_cues.c -ldl -lm -o "$d/test"
cd "$d"
cp current.so "$testso"
"${run[@]}" ./test "$testso" check
if [[ -n $old ]];then
 cp "$old" "$testso"
 "${run[@]}" ./test "$testso" old
 cp current.so "$testso"
 "${run[@]}" ./test "$testso" restore
fi
