#!/usr/bin/env python3
"""End-to-end compressed file -> native browser -> scratch engine audio tests.

These test the OPTIONAL FFmpeg executable decoder available on this Linux
machine; they cannot establish whether an MPC Live 3 has that executable.
"""
from pathlib import Path
import math
import os
import shutil
import struct
import subprocess
import tempfile
import wave

ROOT=Path(__file__).resolve().parents[1]

def run(*args):
    subprocess.run(list(map(str,args)),check=True)

def main():
    if not shutil.which('ffmpeg'):
        print('SKIP native FFmpeg tests (FFmpeg not found)');return
    # Explicit desktop-only override. Device builds require the bundled VST/bin/ffmpeg.
    os.environ['VS_FFMPEG_EXEC'] = str(Path(shutil.which('ffmpeg')).resolve())
    with tempfile.TemporaryDirectory() as tmp:
        tmp=Path(tmp)
        source=tmp/'source.wav'
        with wave.open(str(source),'wb') as w:
            w.setnchannels(2);w.setsampwidth(2);w.setframerate(44100)
            b=bytearray()
            for i in range(44100):
                v=int(12500*math.sin(i*2*math.pi*440/44100))
                b.extend(struct.pack('<hh',v,-v))
            w.writeframes(b)
        exe=tmp/'test_direct'
        run('gcc','-std=c11','-DVS_ENABLE_FFMPEG','-O2','-Wall','-Wextra','-Werror',
            '-I'+str(ROOT/'tests'),ROOT/'native/engine.c',ROOT/'native/browser.c',
            ROOT/'tests/test_direct_formats.c','-lm','-pthread','-o',exe)
        for i,ext in enumerate(('.mp3','.flac','.m4a','.ogg','.aiff'),1):
            target=tmp/f'sample_{i}{ext}'
            args=['ffmpeg','-nostdin','-loglevel','error','-y','-i',str(source)]
            if ext=='.m4a': args+=['-c:a','aac','-b:a','128k']
            args+=[str(target)]
            run(*args)
            root=tmp/f'slot_{i}'
            root.mkdir()
            shutil.copy(target,root/target.name)
            run(exe,root,target.name)
        print('PASS: five compressed/alternate formats load through native browser with audio output')

if __name__=='__main__':main()
