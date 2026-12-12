"""Update the production nine-page skin while preserving TAKE controls."""
from make_skin_m7g import (D, Image, ImageDraw, txt, cuepad, patterns_panel, bankpad,
                           CUE_POS,CUE_W,CUE_H,btn,value,cue_id,cue_note_id)
import json
path=D/'TUI.json'
obj=json.loads(path.read_text())
pages={t['tabName']:t['componentDefinition']['componentsData'] for t in obj['pageData']['tabs']}
deck=pages['M7G']
deck[:]=[a for a in deck if a['componentData']['name'] not in
         [n for i in range(1,9) for n in (f'hot{i}',f'Cue {i} MIDI note')]]
for a in deck:
    if a['componentData']['name']=='Active scratch technique':
        a['bounds']['bounds']='1056 220 172 26'
for i,(x,y) in enumerate(CUE_POS,1):
    cuepad(i)
    deck += [btn(f'CUE {i}',cue_id(i),x,y,CUE_W,CUE_H,f'hot{i}',2,1),
             value(cue_note_id(i),x+17,y+CUE_H,84,20,f'Cue {i} MIDI note',12,'ffd5dfe5')]
im=Image.open(D/'deck_panel.png').convert('RGB')
d=ImageDraw.Draw(im)
d.rectangle((790,231,1238,405),fill=im.getpixel((805,320)))
txt(d,(799,239),'8 SCRATCHES  /  8 HOT CUES',12,'#a9b8c2',True)
txt(d,(793,265),'HOT CUES   /   ARM TO STORE',11,'#dde4e8',True)
im.save(D/'deck_panel.png')
patterns_panel()
labels=[f'Cue {i}' for i in range(1,9)]+['Baby','Forward','Chirp','Transform','Flare','Crab','Tear','Stab']
for j in range(16):
    row,col=divmod(j,4)
    i=(3-row)*4+col+1
    key=f'bankpad{i:02d}'
    bankpad(key,i,labels[i-1])
    pid=cue_id(i) if i<=8 else (66+i if i<16 else 111)
    pages['PATS'][j]=btn(labels[i-1],pid,36+col*304,133+row*100,283,81,key,2,1)
path.write_text(json.dumps(obj,indent=2)+'\n')
