#!/usr/bin/env python3
"""Convert an audio recording into one Vinyl Scratch G2 native sample slot.

Supported input depends on the installed FFmpeg decoder. This script uses only
standard Python modules; it never executes a shell or overwrites an existing
slot unless FFmpeg successfully creates a valid PCM WAV in a temp file.
"""
import argparse
import os
import shutil
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

MAX_SECONDS = 45
RATE = 44100
FORMATS = (
    '.wav', '.wave', '.mp3', '.mp2', '.flac', '.ogg', '.oga', '.opus',
    '.aif', '.aiff', '.aifc', '.m4a', '.aac', '.mp4', '.caf', '.wma', '.webm', '.alac'
)


def convert(source: Path, slot: int, target_dir: Path, ffmpeg: str = 'ffmpeg') -> Path:
    if slot < 1 or slot > 8:
        raise ValueError('Choose a record slot between 1 and 8.')
    if not source.is_file():
        raise FileNotFoundError(f'Audio file not found: {source}')
    if source.suffix.lower() not in FORMATS:
        raise ValueError(f'Unsupported extension: {source.suffix}. Supported: {", ".join(FORMATS)}')
    program = shutil.which(ffmpeg)
    if not program:
        raise FileNotFoundError('FFmpeg is required. Install it first (macOS: brew install ffmpeg).')
    target_dir.mkdir(parents=True, exist_ok=True)
    output = target_dir / f'{slot}.wav'
    fd, tmp_path = tempfile.mkstemp(prefix=f'.slot-{slot}-', suffix='.wav', dir=target_dir)
    os.close(fd)
    try:
        command = [program, '-nostdin', '-hide_banner', '-loglevel', 'error',
                   '-y', '-i', str(source), '-map', '0:a:0', '-vn',
                   '-t', str(MAX_SECONDS), '-ac', '2', '-ar', str(RATE),
                   '-c:a', 'pcm_s16le', tmp_path]
        completed = subprocess.run(command, capture_output=True, text=True, check=False, timeout=120)
        if completed.returncode:
            raise ValueError('Audio decode failed: ' + (completed.stderr.strip() or 'Unknown FFmpeg error'))
        # WAV may contain extra metadata chunks; ffprobe verifies the codec and frames.
        probe = shutil.which('ffprobe')
        if probe:
            inspect = subprocess.run([probe, '-v', 'error', '-select_streams', 'a:0',
                    '-show_entries', 'stream=codec_name,sample_rate,channels',
                    '-of', 'default=noprint_wrappers=1', tmp_path],
                    capture_output=True, text=True, timeout=20)
            if inspect.returncode or not all(v in inspect.stdout for v in
                        ('pcm_s16le', 'sample_rate=44100', 'channels=2')):
                raise ValueError('Converted file did not validate as 44.1 kHz stereo PCM WAV.')
        if os.stat(tmp_path).st_size < 48:
            raise ValueError('The input file had no usable audio.')
        os.replace(tmp_path, output)
        return output
    finally:
        if os.path.exists(tmp_path):
            os.unlink(tmp_path)


def main(argv=None):
    parser = argparse.ArgumentParser(description='Load MP3, FLAC, OGG, AIFF, M4A and more into Vinyl Scratch G2 slots.')
    parser.add_argument('audio', type=Path, help='Audio recording (MP3, WAV, M4A, FLAC, OGG, AIFF, etc.)')
    parser.add_argument('--slot', type=int, choices=range(1,9), metavar='1..8', required=True,
                        help='Destination deck slot, 1–8')
    parser.add_argument('--samples', type=Path, default=Path(__file__).resolve().parent / 'samples',
                        help='Plugin samples folder; default native/samples')
    args = parser.parse_args(argv)
    try:
        output = convert(args.audio.expanduser().resolve(), args.slot, args.samples.expanduser().resolve())
    except (OSError, ValueError, subprocess.TimeoutExpired) as error:
        print(f'IMPORT FAILED: {error}', file=sys.stderr)
        return 1
    print(f'IMPORTED: {args.audio.name} → slot {args.slot}: {output}')
    print('Audio: stereo PCM WAV, 44.1 kHz, first 45 seconds. No input file was changed.')
    return 0


if __name__ == '__main__':
    sys.exit(main())
