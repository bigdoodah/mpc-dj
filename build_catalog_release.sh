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
    <version>1.3.9.0</version>
    <uiversion>0.1.0.0</uiversion>
</plugincontent>
XML
cat > "$stage/pluginlist-entry.xml" <<'XML'
<PLUGIN name="MPC DJ" descriptiveName="MPC DJ" format="VST" category="Synth" manufacturer="VinylG2" version="1.3.9" file="/nvme/VST2 Plugins/VinylG2 - VST - MPC DJ/VST/vinyl_scratch_g2_sc1000_raw-arm64.so" uid="566e5254" isInstrument="1" fileTime="0" infoUpdateTime="0" numInputs="0" numOutputs="2" isShell="0"/>
XML
python3 "$catalog/tools/release.py" --so "$stage/$so" --skin "$plug" --entry "$stage/pluginlist-entry.xml" \
 --so-path "VST/$so" --version 1.3.9 --id mpc-dj --repo bigdoodah/mpc-dj --license GPL-2.0-only \
 --user-data VST/samples --about "Touchscreen scratch instrument with controller MIDI Learn, Touch MIDI and WAV export." -o dist
python3 - "$stage/base" <<'PYZIP'
from pathlib import Path
from zipfile import ZipFile
import hashlib, sys
stage = Path(sys.argv[1])
f = Path("dist/MPC-DJ-1.3.9-mpc-aarch64.zip")
tmp = f.with_suffix(".tmp")
root = "MPC-DJ-1.3.9"
hashes = {}
with ZipFile(f) as src, ZipFile(tmp, "w") as out:
    for entry in src.infolist():
        path = entry.filename.removeprefix(root+"/")
        if path == "SHA256SUMS":
            continue
        payload = src.read(entry)
        if path == "INSTALL.md":
            payload = payload.replace(b"Tested on an MPC Live III.", b"This v1.3.9 package has not been tested on a physical MPC.")
            payload = Path("docs/Release-1.3.9.md").read_bytes() + b"\n" + payload
        out.writestr(entry, payload)
        if not entry.is_dir():
            hashes[path] = hashlib.sha256(payload).hexdigest()
    for name in ("Install_and_Use.md", "Build_Verification.txt", "COPYING-GPL-2.0.txt"):
        out.write(stage/name, f"{root}/{name}", compress_type=8)
        hashes[name] = hashlib.sha256((stage/name).read_bytes()).hexdigest()
    out.writestr(f"{root}/SHA256SUMS", "".join(f"{h}  {p}\n" for p,h in sorted(hashes.items())))
tmp.replace(f)
PYZIP
cp "$stage/base/Corresponding_Source.zip" dist/MPC-DJ-1.3.9-source.zip
python3 "$catalog/tools/catalog_check.py" dist/MPC-DJ-1.3.9-mpc-aarch64.zip --catalog --expect-id mpc-dj --expect-repo bigdoodah/mpc-dj
