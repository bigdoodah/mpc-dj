"""Generate MPC DJ controller .conf profiles using documented MIDI tuples."""
from dataclasses import dataclass
from pathlib import Path
import csv
import sys

COMMIT = "1708154286f80f7073d5aef2bf5276d96a982488"
UPSTREAM = f"https://github.com/mixxxdj/mixxx/tree/{COMMIT}/res/controllers"
ORIGINAL = "https://www.numark.com/product/dj2go2"
MIDI_FLX4 = "https://downloads.support.alphatheta.com/software_info/dj-controllers/DDJ-FLX4/DDJ-FLX4_MIDI_message_List_E1.pdf"
MIDI_400 = "https://downloads.support.alphatheta.com/software_info/dj-controllers/DDJ-400/DDJ-400_MIDI_Message_List_E1.pdf"

@dataclass(frozen=True)
class Model:
    slug: str
    title: str
    # Use 1-based MIDI channels here (as shown on the MPC), not status-byte nibbles.
    deck: tuple
    pads: tuple
    jog: int
    touch: int | None
    play: int
    cue: int
    stop: int
    stop_button: str
    pad_start: int
    fader: tuple | None
    jog_format: str
    resolution: int
    source: str
    notes: str
    extra: str = ""

MODELS = (
 Model("numark-dj2go2", "Numark DJ2GO2 (original)", (1,2), (5,6), 6,None,0,1,2,
       "SYNC",1,None,"twos",236,"Numark_DJ2GO2_Touch.midi.xml",
       "CUES pad mode. No touch sensor. The first movement grabs the platter.", ORIGINAL),
 Model("numark-dj2go2-touch","Numark DJ2GO2 Touch",(1,2),(5,6),6,6,0,1,2,
       "SYNC",1,None,"twos",236,"Numark_DJ2GO2_Touch.midi.xml",
       "CUES pad mode. Touch and turn the top of the jog."),
 Model("pioneer-ddj-flx4","Pioneer DJ DDJ-FLX4",(1,2),(8,10),34,54,11,12,14,
       "SHIFT + PLAY",0,(7,31),"offset",720,"Pioneer-DDJ-FLX4.midi.xml",
       "Use HOT CUE mode and vinyl-mode jog messages. Crossfader uses the coarse MIDI byte.",MIDI_FLX4),
 Model("pioneer-ddj-400","Pioneer DJ DDJ-400",(1,2),(8,10),34,54,11,12,71,
       "SHIFT + PLAY",0,(7,31),"offset",720,"Pioneer-DDJ-400.midi.xml",
       "Use HOT CUE mode and vinyl-mode jog messages. Crossfader uses the coarse MIDI byte.",MIDI_400),
 Model("pioneer-ddj-sb3","Pioneer DJ DDJ-SB3",(1,2),(8,9),34,54,11,12,71,
       "SHIFT + PLAY",0,(7,31),"offset",720,"Pioneer-DDJ-SB3.midi.xml",
       "Use HOT CUE mode, vinyl-mode jog messages and decks 1/2, not 3/4. Crossfader uses the coarse MIDI byte."),
 Model("numark-mixtrack-pro-fx","Numark Mixtrack Pro FX",(1,2),(5,6),6,6,0,1,2,
       "SYNC",20,None,"twos",1024,"Numark Mixtrack Pro FX.midi.xml",
       "HOT CUE pad mode. Use the top of the jog. Do not use the hardware Fader Cuts pad mode."),
 Model("numark-mixtrack-platinum-fx","Numark Mixtrack Platinum FX",(1,2),(5,6),6,6,0,1,2,
       "SYNC",20,None,"twos",1024,"Numark Mixtrack Platinum FX.midi.xml",
       "HOT CUE pad mode, decks 1/2 only. Do not use the hardware Fader Cuts pad mode."),
 Model("hercules-inpulse-300","Hercules DJControl Inpulse 300",(2,3),(7,8),10,8,7,6,5,
       "SYNC",0,(1,0),"twos",248,"Hercules_DJControl_Inpulse_300.midi.xml",
       "Original 300, not MK2. Use HOT CUE mode and touch and turn the top of the jog."),
 Model("hercules-inpulse-500","Hercules DJControl Inpulse 500",(2,3),(7,8),10,8,7,6,5,
       "SYNC",0,(1,0),"twos",720,"Hercules_DJControl_Inpulse_500.midi.xml",
       "Use HOT CUE mode and touch and turn the top of the jog."),
)

def generate(root: Path):
    index = []
    root.mkdir(parents=True, exist_ok=True)
    for model in MODELS:
        for side in range(2):
            name = ("left", "right")[side]
            channel = model.deck[side]
            for version in ("v1.1.0", "v1.1.1"):
                # Non-Numark-fader models have one file per side for either build.
                if model.fader is not None and version == "v1.1.1":
                    continue
                group = "both-versions" if model.fader else version
                fader_ch, fader_cc = model.fader or ((16,8) if version == "v1.1.1" else (channel,22))
                fader_label = "Hardware crossfader" if model.fader or version == "v1.1.1" else "Same-deck LEVEL/GAIN knob"
                rows = {
                    "jog": (channel, "cc", model.jog, model.jog_format, f"{128/model.resolution:.8f}",0),
                    "fader": (fader_ch,"cc",fader_cc,"abs","1",0),
                    "play": (channel,"note",model.play,"abs","1",0),
                    "stop": (channel,"note",model.stop,"abs","1",0),
                    "cue": (channel,"note",model.cue,"abs","1",0),
                }
                if model.touch is not None:
                    rows["touch"] = (channel,"note",model.touch,"abs","1",0)
                for i in range(4):
                    rows[f"cue{i+1}"] = (model.pads[side],"note",model.pad_start+i,"abs","1",0)
                directory = root / group / model.slug / name
                directory.mkdir(parents=True,exist_ok=True)
                header = [
                    f"# {model.title} — {name} deck", f"# Use with {group}.",
                    f"# Stop: {model.stop_button}. Crossfader: {fader_label}.",
                    f"# {model.notes}", "# Factual MIDI address reference: Mixxx, pinned in README.",
                ]
                data = [f"{a} {' '.join(map(str,r))}" for a,r in rows.items()]
                (directory/"dj-controller.conf").write_text("\n".join(header+data)+"\n",encoding="utf-8")
                for action,row in rows.items():
                    index.append((group,model.title,name,action,*row))
    with (root/"MIDI-Assignments.csv").open("w",encoding="utf-8",newline="") as h:
        writer=csv.writer(h,lineterminator="\n")
        writer.writerow(("version","model","deck","action","channel","type","number","mode","scale","invert"))
        writer.writerows(index)

if __name__ == "__main__":
    generate(Path(sys.argv[1]))
