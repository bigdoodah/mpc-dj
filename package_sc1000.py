#!/usr/bin/env python3
"""Assemble MPC DJ and validate the portable Gen2 catalog asset."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parent
VERSION = "2.0.1"
FOLDER = "VinylG2 - VST - MPC DJ"
LIBRARY = "vinyl_scratch_g2_sc1000_raw-arm64.so"
DECODER_SHA = "2f83f8a4778d0398e03b61219ca92eaba9bc677444f3254f031ffcda2867fe15"
ABOUT = "Five-tab scratch instrument with eight cues, Touch MIDI, host transport and a gesture recorder."

def run(*args):
    subprocess.run([sys.executable, *args], check=True)

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ("catalog", "decoder-exe", "binaries", "skin", "output"):
        parser.add_argument("--" + key, type=Path, required=True)
    a = parser.parse_args()
    tools = a.catalog / "tools"
    if hashlib.sha256(a.decoder_exe.read_bytes()).hexdigest() != DECODER_SHA:
        raise ValueError("Expected the offline ARM64 decoder described in third_party/ffmpeg")
    skin = json.loads((a.skin / "TUI.json").read_bytes())["pageData"]["tabs"]
    if [tab["tabName"].upper() for tab in skin] != ["DECK", "SCRATCH", "SAMPLES", "STUDIO", "SETTINGS"]:
        raise ValueError("Generate the five-tab skin with node skin.cjs first")
    top = "MPC-DJ-" + VERSION
    asset = top + "-mpc-aarch64.zip"
    with TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        plug = tmp / FOLDER
        vst = plug / "VST"
        (vst / "bin").mkdir(parents=True)
        (vst / "samples").mkdir()
        shutil.copytree(a.skin, plug / "Plugin Skins")
        for file in ("raw-touch.conf", "dj-controller.conf.example"):
            shutil.copy2(ROOT / "native" / file, vst / file)
        shutil.copy2(ROOT / "packaging/samples-README.txt", vst / "samples/README.txt")
        shutil.copy2(ROOT / "packaging/version.xml", plug / "version.xml")
        shutil.copy2(ROOT / "LICENSE", plug / "LICENSE-GPL-2.0.txt")
        shutil.copy2(ROOT / "LICENSE-MIT", plug / "LICENSE-MIT.txt")
        for file in ("COPYING.GPLv2", "COPYING.LGPLv2.1"):
            shutil.copy2(ROOT / "third_party/ffmpeg" / file, vst / "bin" / file)
        shutil.copy2(a.decoder_exe, vst / "bin/ffmpeg")
        (vst / "bin/ffmpeg").chmod(0o755)
        companion = LIBRARY.replace("arm64", "arm32")
        shutil.copy2(a.binaries / companion, vst / companion)
        (vst / companion).chmod(0o755)
        run(tools / "release.py", "--so", a.binaries / LIBRARY, "--skin", plug,
            "--entry", ROOT / "packaging/pluginlist-entry.xml", "--so-path", "VST/" + LIBRARY,
            "--version", VERSION, "--id", "mpc-dj", "--repo", "bigdoodah/mpc-dj",
            "--license", "GPL-2.0-only", "--user-data", "VST/samples", "--about", ABOUT, "-o", tmp)
        # Keep both file entries used by the tested MPC skin. The catalog targets ARM64.
        a.output.mkdir(parents=True, exist_ok=True)
        sums = []
        with ZipFile(tmp / asset) as src, ZipFile(tmp / "checked.zip","w") as out:
            for info in src.infolist():
                rel = info.filename.removeprefix(top + "/")
                if rel == "SHA256SUMS":
                    continue
                data = src.read(info)
                if rel == "portable/" + FOLDER + "/plugin.json":
                    descriptor = json.loads(data)
                    descriptor["file32"] = "VST/" + companion
                    data = (json.dumps(descriptor, indent=2) + "\n").encode()
                if rel == "INSTALL.md":
                    data = data.replace(b"Tested on an MPC Live III.", b"Private 2.0.1 test for MPC Key 37 G2 and MPC Live III. Hardware verification is pending.")
                out.writestr(info, data)
                sums.append(hashlib.sha256(data).hexdigest() + "  " + rel + "\n")
            out.writestr(src.getinfo(top + "/SHA256SUMS"), "".join(sorted(sums, key=lambda s:s[66:])))
        with ZipFile(tmp / "checked.zip") as result:
            if result.testzip():
                raise ValueError("Invalid ZIP")
            result.extractall(tmp / "check")
        run(ROOT / "tests/check_identity.py", tmp / "check" / top / "portable" / FOLDER)
        run(tools / "catalog_check.py", tmp / "checked.zip", "--catalog", "--require-portable",
            "--expect-id", "mpc-dj", "--expect-repo", "bigdoodah/mpc-dj")
        shutil.copyfile(tmp / "checked.zip", a.output / asset)
        print(a.output / asset, hashlib.sha256((a.output / asset).read_bytes()).hexdigest())

if __name__ == "__main__":
    main()
