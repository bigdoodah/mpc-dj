"""Regression check for the published VST2 instrument and automation layout."""
from pathlib import Path
import hashlib
import json
import sys
from xml.etree import ElementTree

folder = Path(sys.argv[1])
name = "VinylG2 - VST - MPC DJ"
binary = "VST/vinyl_scratch_g2_sc1000_raw-arm64.so"
meta = json.loads((folder / "mpc-plugin.json").read_bytes())
vst = json.loads((folder / "plugin.json").read_bytes())
xml = ElementTree.parse(folder / "plugin-meta.xml").getroot()
assert folder.name == name and (folder / binary).is_file()
assert meta["id"] == "mpc-dj" and meta["folder"] == "portable/" + name
assert meta["so"] == vst["file64"] == binary
assert xml.get("file") == "%payload-path%/" + name + "/" + binary
assert meta["uid"] == xml.get("uid") == "566e5254" and int(vst["uid"],16) == 0x566e5254
assert meta["name"] == vst["name"] == xml.get("name") == "MPC DJ"
assert meta["manufacturer"] == vst["manufacturer"] == xml.get("manufacturer") == "VinylG2"
assert "VST/samples" in meta["user_data"]
params = json.loads((Path(__file__).resolve().parents[1] / "native" / "params.json").read_bytes())
keys = "".join(p["key"]+"\n" for p in params[:568])
assert hashlib.sha256(keys.encode()).hexdigest() == "dc0fe176379a21204a44910db6115b7db4dfe07254db93e1b2d8f241c519b3c2"
print("PASS MPC DJ identity, ARM64 path, samples location and first 568 parameter indices")
