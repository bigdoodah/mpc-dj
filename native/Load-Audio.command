#!/bin/bash
# Mac: double-click, choose audio and slot, imports to native/samples.
set -euo pipefail
cd -- "$(dirname -- "$0")"
if ! command -v ffmpeg >/dev/null; then
  echo 'FFmpeg is required to import compressed audio.'
  echo 'On a Mac with Homebrew installed, run: brew install ffmpeg'
  read -r -p 'Press Enter to close…' _
  exit 1
fi
SOURCE="$(osascript -e 'POSIX path of (choose file with prompt "Choose audio for Vinyl Scratch G2 (MP3, FLAC, M4A, OGG, WAV, AIFF, etc.)")' 2>/dev/null || true)"
if [[ -z "$SOURCE" ]]; then exit 0; fi
SLOT="$(osascript -e 'set choices to {"1", "2", "3", "4", "5", "6", "7", "8"}' -e 'set picked to choose from list choices with prompt "Load into which vinyl slot?" default items {"1"}' -e 'if picked is false then return ""' -e 'return item 1 of picked' 2>/dev/null || true)"
if [[ -z "$SLOT" ]]; then exit 0; fi
python3 import_audio.py "$SOURCE" --slot "$SLOT"
read -r -p 'Press Enter to close…' _
