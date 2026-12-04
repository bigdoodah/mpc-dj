#!/usr/bin/env bash
# Build an offline-only, statically linked ARM64 FFmpeg for local audio import.
set -euo pipefail
if [ "$#" -ne 1 ]; then echo 'Usage: build_ffmpeg_arm64.sh /path/to/ffmpeg-8.0.1-source'; exit 2; fi
z="$(realpath "${ZIG:-$(command -v zig)}")"
src="$(realpath "$1")"
cd "$src"
mkdir -p .tool
for sub in cc ar ranlib; do
 target=''
 if [ "$sub" = 'cc' ]; then target=' -target aarch64-linux-musl -static'; fi
 printf '#!/usr/bin/env bash\nexec "%s" %s%s "$@"\n' "$z" "$sub" "$target" > ".tool/$sub"
 chmod +x ".tool/$sub"
done
./configure --arch=aarch64 --target-os=linux --enable-cross-compile \
 --cc="$src/.tool/cc" --ld="$src/.tool/cc" --ar="$src/.tool/ar" --ranlib="$src/.tool/ranlib" \
 --pkg-config=false --disable-everything --disable-autodetect --disable-network \
 --disable-doc --disable-debug --disable-asm --disable-ffplay --disable-ffprobe \
 --disable-avdevice --disable-swscale --disable-shared --enable-static --enable-small \
 --enable-ffmpeg --enable-protocol=file,pipe \
 --enable-demuxer=mov,mp3,flac,wav,aiff,aac,ogg,caf,asf,matroska \
 --enable-decoder=aac,aac_latm,mp3,mp3float,flac,vorbis,opus,alac,wmav1,wmav2,pcm_s8,pcm_u8,pcm_s16le,pcm_s24le,pcm_s32le,pcm_f32le,pcm_f64le,pcm_s16be,pcm_s24be,pcm_s32be,pcm_f32be,pcm_f64be \
 --enable-encoder=pcm_f32le --enable-muxer=pcm_f32le --enable-filter=aresample,aformat,anull,atrim
make -j "${FFMPEG_JOBS:-8}" ffmpeg_g
cp -p ffmpeg_g ffmpeg
