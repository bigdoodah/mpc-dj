#!/usr/bin/env python3
"""End-to-end native import smoke tests using FFmpeg and the tested engine."""
from pathlib import Path
import importlib.util
import math
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest
import wave

ROOT=Path(__file__).resolve().parents[1]
SPEC=importlib.util.spec_from_file_location('vinyl_import',ROOT/'native'/'import_audio.py')
MODULE=importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)

@unittest.skipUnless(shutil.which('ffmpeg') and shutil.which('ffprobe'), 'FFmpeg/FFprobe not installed')
class ImportTests(unittest.TestCase):
    def setUp(self):
        self.temp=tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.base=Path(self.temp.name)
        self.wav=self.base/'test source.wav'
        with wave.open(str(self.wav),'wb') as w:
            w.setnchannels(2);w.setsampwidth(2);w.setframerate(44100)
            samples=[]
            for i in range(22050):
                v=int(8000*math.sin(i*2*math.pi*440/44100))
                samples.append(struct.pack('<hh',v,-v))
            w.writeframes(b''.join(samples))
        self.samples=self.base/'samples'

    def test_mp3_flac_ogg_aiff_m4a_conversion(self):
        formats=['.mp3','.flac','.ogg','.aiff','.m4a']
        for slot,ext in enumerate(formats,1):
            source=self.base/f'input_{slot}{ext}'
            args=['ffmpeg','-hide_banner','-nostdin','-loglevel','error','-y','-i',str(self.wav)]
            if ext=='.m4a':args+=['-c:a','aac','-b:a','128k']
            args.append(str(source))
            subprocess.run(args,check=True,capture_output=True)
            out=MODULE.convert(source,slot,self.samples)
            self.assertTrue(out.exists())
            info=subprocess.check_output(['ffprobe','-v','error','-select_streams','a:0',
                '-show_entries','stream=codec_name,sample_rate,channels',
                '-of','default=noprint_wrappers=1',str(out)],text=True)
            self.assertIn('pcm_s16le',info)
            self.assertIn('sample_rate=44100',info)
            self.assertIn('channels=2',info)
            self.assertGreater(out.stat().st_size,1000)
        # The native engine must now render the imported MP3 into the WAV slot
        # and be able to switch to the imported FLAC -> WAV slot.
        compile_cmd=['gcc','-std=c11','-O2','-Wall','-Wextra','-Werror',
          '-I'+str(ROOT/'tests'),str(ROOT/'native'/'engine.c'),str(ROOT/'native'/'browser.c'),str(ROOT/'tests'/'test_engine.c'),
          '-lm','-pthread','-o',str(self.base/'test_engine')]
        subprocess.run(compile_cmd,check=True,capture_output=True)
        # Our existing audio tests assume slot 8 is empty and slot 2 playable;
        # both are true of this test fixture.
        p=subprocess.run([str(self.base/'test_engine'),str(self.samples)],
                         capture_output=True,text=True,check=True)
        self.assertIn('PASS',p.stdout)

    def test_failed_import_keeps_existing_slot(self):
        good=MODULE.convert(self.wav,1,self.samples)
        before=good.read_bytes()
        bad=self.base/'broken.mp3';bad.write_text('not audio')
        with self.assertRaises(ValueError):MODULE.convert(bad,1,self.samples)
        self.assertEqual(before,good.read_bytes())

    def test_invalid_slot(self):
        with self.assertRaises(ValueError):MODULE.convert(self.wav,9,self.samples)

if __name__=='__main__':unittest.main(verbosity=2)
