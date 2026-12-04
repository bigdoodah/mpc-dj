#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
z="${ZIG:-zig}"
target="${1:-aarch64-linux-gnu.2.17}"
dir="${2:-native/build/sc1000}"
mkdir -p "$dir"
python3 native/generate_param_table.py
"$z" cc -target "$target" -O2 -DNDEBUG -fPIC -fvisibility=hidden -D_GNU_SOURCE \
  -DVS_ENABLE_FFMPEG -DVS_RAW_EXPERIMENT -I native -I tests -std=c11 -shared \
  native/{engine,browser,vst2_arm64_bridge,raw_touch,scratch_midi}.c -ldl -lm -lpthread \
  -Wl,-z,defs -Wl,--strip-all -Wl,-soname,vinyl_scratch_g2_sc1000_raw-arm64.so \
  -o "$dir/vinyl_scratch_g2_sc1000_raw-arm64.so"
