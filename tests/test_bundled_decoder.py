#!/usr/bin/env python3
"""Prove the C decoder resolves VST/bin/ffmpeg without PATH or an override.

Test is on Linux x86_64: symlink host FFmpeg into the same plugin-relative
location. This does NOT prove the AArch64 executable runs on MPC hardware.
"""
from pathlib import Path
import os
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
FFMPEG = shutil.which('ffmpeg')

def main():
    if not FFMPEG:
        print('SKIP: no FFmpeg for bundled decoder test')
        return
    with tempfile.TemporaryDirectory() as directory:
        vst = Path(directory) / 'MPC Test' / 'VST'
        (vst / 'bin').mkdir(parents=True)
        (vst / 'samples').mkdir()
        (vst / 'bin' / 'ffmpeg').symlink_to(Path(FFMPEG).resolve())
        name = 'sample.mp3'
        subprocess.run([FFMPEG, '-nostdin', '-loglevel', 'error', '-y',
                        '-i', os.environ['VS_TEST_SAMPLE_SOURCE'],
                        str(vst / 'samples' / name)], check=True)
        test = vst / 'test_bundled_decoder'
        subprocess.run(['gcc','-std=c11','-O2','-Wall','-Wextra','-Werror',
                        '-DVS_ENABLE_FFMPEG', '-I'+str(ROOT / 'tests'),
                        str(ROOT / 'native/engine.c'), str(ROOT / 'native/browser.c'),
                        str(ROOT / 'tests/test_direct_formats.c'),
                        '-ldl','-pthread','-lm','-o',str(test)], check=True)
        env = os.environ.copy()
        env.pop('VS_FFMPEG_EXEC', None)
        env['PATH'] = '/a/path/without/ffmpeg'
        subprocess.run([str(test), str(vst / 'samples'), name],
                       check=True, env=env)
        print('PASS: plugin-relative VST/bin/ffmpeg works without FFmpeg in PATH')

if __name__ == '__main__':
    main()
