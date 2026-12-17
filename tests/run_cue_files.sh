#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
t=$(mktemp -d)
trap 'rm -rf "$t"' EXIT
mkdir "$t/samples"
python3 tests/make_test_tones.py "$t/samples"
python - "$t/samples" <<'PY'
import sys,wave,math,struct
for i in range(1,9):
 with wave.open(sys.argv[1]+'/cue%d.wav'%i,'wb') as w:
  w.setparams((2,2,44100,0,'NONE','NONE'))
  w.writeframes(b''.join(struct.pack('<h',int(8000*math.sin(2*math.pi*(100+i*100)*k/44100)))*2 for k in range(44100))*3)
PY
touch "$t/samples/zzbad.wav"
gcc -std=c11 -Wall -Wextra -Werror -Itests -Inative tests/test_cue_files.c -ldl -lm -o "$t/check"
gcc -std=c11 -O1 -Wall -Wextra -Werror -Itests -Inative -D_GNU_SOURCE -DVS_ENABLE_FFMPEG -DVS_RAW_EXPERIMENT -fPIC -shared native/{engine,browser,vst2_arm64_bridge,raw_touch,scratch_midi}.c -lm -pthread -ldl -o "$t/test.so"
"$t/check" "$t/test.so"
