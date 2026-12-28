#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
z="${ZIG:-zig}"
target="${1:-arm-linux-gnueabihf.2.17}"
dir="${2:-native/build/sc1000}"
mkdir -p "$dir"

"$z" cc -target "$target" -mcpu=cortex_a17 -O2 -DNDEBUG -fPIC -fvisibility=hidden -D_GNU_SOURCE \
  -DVS_RAW_EXPERIMENT -I native -I tests -std=c11 -shared \
  native/{engine,browser,vst2_arm64_bridge,raw_touch,scratch_midi}.c -ldl -lm -lpthread \
  -Wl,-z,defs -Wl,--strip-all -Wl,-soname,vinyl_scratch_g2_sc1000_raw-arm32.so \
  -o "$dir/vinyl_scratch_g2_sc1000_raw-arm32.so"
