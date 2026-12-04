"""Check the controller page, without changing any pre-v1.1 page or Q-Link."""
import json
import sys
from pathlib import Path
native = Path(__file__).resolve().parents[1]/"native"
old = Path(sys.argv[1])/"native"
def load(root, path):
    return json.loads((root/path).read_text())
old_params, params = (load(x,"params.json") for x in (old,native))
assert len(old_params)==171 and params[:171]==old_params
assert [p["key"] for p in params[171:]]==[
    "dj_profile","dj_target","dj_learn","dj_clear","dj_save","dj_cancel","dj_mode",
    "dj_sensitivity","dj_invert","dj_status","dj_binding"]
assert all(not p["automatable"] for p in params[171:])
old_tabs, tabs = (load(x,"skin_m7g/TUI.json")["pageData"]["tabs"] for x in (old,native))
assert tabs[:-1]==old_tabs and tabs[-1]["tabName"]=="DJ MIDI"
old_q, q = (load(x,"skin_m7g/Q-Links.json") for x in (old,native))
assert q["Program Mode Q-Links"]==old_q["Program Mode Q-Links"]
rows=q["Screen Mode Q-Links"]["map"]
assert rows[:-1]==old_q["Screen Mode Q-Links"]["map"]
assert (rows[-1]["Tab"],rows[-1]["SubTab"])==(tabs[-1]["fnKeyIndex"]+1,tabs[-1]["fnKeySubIndex"]+1)
controls = tabs[-1]["componentDefinition"]["componentsData"]
assert set(range(171,182))=={int(c["componentData"]["data"]["handleName"].split()[-1]) for c in controls}
print("PASS DJ MIDI widget binding, Q-Link, and all original parameters/pages unchanged")
