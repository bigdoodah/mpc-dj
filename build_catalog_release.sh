#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
if [[ $# -ne 2 ]]; then
  echo "Usage: $0 /path/to/open-mpc/mpc-vst-plugins /path/to/ffmpeg" >&2
  exit 2
fi
catalog=$(realpath "$1")
decoder=$(realpath "$2")
python3 native/five_params.py
node skin.cjs
node native/overview.cjs
node native/base_selection.cjs
node native/selection.cjs
bash build_sc1000.sh
bash build32.sh
node verify-ui.cjs
python3 package_sc1000.py --catalog "$catalog" --decoder-exe "$decoder" --binaries native/build/sc1000 --skin art --output dist
