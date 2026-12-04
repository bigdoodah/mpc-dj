#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
[[ $# == 2 ]] || { echo "Usage: $0 /path/to/open-mpc/mpc-vst-plugins /path/to/ffmpeg"; exit 2; }
catalog=$(realpath "$1")
decoder=$(realpath "$2")
mkdir -p dist
stage=$(mktemp -d)
trap 'rm -rf "$stage"' EXIT
so=vinyl_scratch_g2_sc1000_raw-arm64.so
sha=2f83f8a4778d0398e03b61219ca92eaba9bc677444f3254f031ffcda2867fe15
printf '%s  %s\n' "$sha" "$decoder" | sha256sum -c -
./build_sc1000.sh aarch64-linux-gnu.2.17 "$stage/build"
python3 package_sc1000.py --binary "$stage/build/$so" --work "$stage/base" --output "$stage/private-input.zip" \
 --decoder-exe "$decoder" --decoder-source third_party/ffmpeg/ffmpeg-8.0.1.tar.xz \
 --decoder-config third_party/ffmpeg/FFmpeg-config.h
plug="$stage/base/VinylG2 - VST - MPC DJ"
mv "$plug/VST/$so" "$stage/$so"
cp LICENSE "$plug/LICENSE-GPL-2.0.txt"
cp LICENSE-MIT "$plug/LICENSE-MIT.txt"
cat > "$plug/version.xml" <<'XML'
<?xml version="1.0" encoding="utf-8"?>
<plugincontent version="1.0">
    <version>1.0.0.0</version>
    <uiversion>0.1.0.0</uiversion>
</plugincontent>
XML
cat > "$stage/pluginlist-entry.xml" <<'XML'
<PLUGIN name="MPC DJ" descriptiveName="MPC DJ" format="VST" category="Synth" manufacturer="VinylG2" version="1.0.0" file="/nvme/VST2 Plugins/VinylG2 - VST - MPC DJ/VST/vinyl_scratch_g2_sc1000_raw-arm64.so" uid="566e5254" isInstrument="1" fileTime="0" infoUpdateTime="0" numInputs="0" numOutputs="2" isShell="0"/>
XML
python3 "$catalog/tools/release.py" --so "$stage/$so" --skin "$plug" --entry "$stage/pluginlist-entry.xml" \
 --so-path "VST/$so" --version 1.0.0 --id mpc-dj --repo bigdoodah/mpc-dj --license GPL-2.0-only \
 --user-data VST/samples --about "Touchscreen scratch instrument with Touch MIDI and WAV export." -o dist
python3 "$catalog/tools/catalog_check.py" dist/MPC-DJ-1.0.0-mpc-aarch64.zip --catalog --expect-id mpc-dj --expect-repo bigdoodah/mpc-dj
