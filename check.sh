set -eo pipefail
export ZIG="${ZIG:-zig}"
bash build_sc1000.sh
bash tests/run_cue_files.sh
bash tests/run_141.sh
