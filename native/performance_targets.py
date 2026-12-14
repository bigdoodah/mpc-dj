"""Run after the bank skin generators. Keep all host bindings intact."""
import json
from itertools import combinations
import make_skin_m7g as ui
from make_skin_m7g import D, Image, ImageDraw, F, rounded
path=D/'TUI.json'
doc=json.loads(path.read_text())
tabs={t['tabName']:t['componentDefinition']['componentsData'] for t in doc['pageData']['tabs']}
labels=[
    [f'Cue {n}' for n in range(1,9)]+['Baby','Forward','Chirp','Transform','CUT','Crab','Tear','Stab'],
    ['Flare','Reverse Stab','2Click Flare','Orbit','Boomerang','Scribble','3Click Flare','Double Chirp','Chirp Flare','Delayed Flare','Double Tear','Crab Orbit','Triplet Chop','Autobahn Mix','Chirp Orbit','Stab Tear Flare']]
names=json.loads((D.parent/'routine_names.json').read_text())
labels.extend([names[:16],names[16:]])
def box(c):
    return list(map(int,c['bounds']['bounds'].split()))
def place(c,*xywh):
    c['bounds']['bounds']=' '.join(map(str,xywh))
def button(c,w,h,label,color,caption=''):
    data=c['componentData']['data']
    for active in (False,True):
        im=Image.new('RGBA',(w,h))
        d=ImageDraw.Draw(im)
        rounded(d,(2,2,w-3,h-3),10,color if active else '#202d35',color,2)
        ink='#101820' if active else color
        if caption:
            d.text((16,20),caption,font=F(14,True),fill=ink,anchor='lm')
        size=22 if caption else (15 if len(label)<8 else 13)
        while d.textlength(label,font=F(size,True))>w-24:size-=1
        d.text((16,56) if caption else (w//2,h//2),label,font=F(size,True),
               fill='#101820' if active else '#fafbff',anchor='lm' if caption else 'mm')
        im.save(D/data['onImage' if active else 'offImage'])
for b,page in enumerate(['PATS','BANK B','BANK C','BANK D']):
    pads=[c for c in tabs[page] if box(c)[2:] in ([283,81],[294,90])]
    assert len(pads)==16
    for c in pads:
        x,y,_,_=box(c)
        col,row=round((x-36)/304),round((y-128)/100)
        i=(3-row)*4+col
        place(c,31+304*col,(129 if not b else 124)+100*row,294,90)
        if b==0:
            desc='HOT CUE' if i<8 else ('HOLD TO MUTE' if i==12 else 'ONE SHOT')
            color='#ff7b74' if i==12 else ('#8ed7ef' if i<8 else '#c5d0d6')
        else:
            beats=[0,1+(i>=13),1+(i>=8),4 if i<12 else 8][b]
            desc=f'{beats} BEAT'+('S' if beats>1 else '')
            color=['',['#60d9ca','#89bdf5','#c2a7fa','#ffc26b'][i//4],'#6cdfc3','#ffbb66'][b]
        button(c,294,90,labels[b][i],color,f'{"ABCD"[b]}{i+1:02d}      {desc}')
# Regenerate header panels with the test version.
for b,low in enumerate("cd"):
    accent=["#6cdfc3","#ffbb66"][b]
    im=Image.new("RGB",(1280,628),"#10171e");d=ImageDraw.Draw(im)
    ui.txt(d,(38,25),["BANK C    /    CUTS & COMBOS","BANK D    /    TURNTABLIST"][b],28,"#f5f8fa",True)
    ui.txt(d,(39,75),f"ONE SHOT    /    SELECT CUE IN A    /    TAP TO RESTART    /    LEARN {low.upper()}01–{low.upper()}16",15,accent,True)
    ui.txt(d,(931,23),"PLAYING     /     MPC DJ 1.3.4",13,accent,True)
    d.line((36,106,1231,106),fill="#435765",width=2);im.save(D/f"scratch_{low}.png")
deck={c['componentData']['name']:c for c in tabs['M7G']}
ui.CUE_W,ui.CUE_H=105,42
for j in range(8):
    x,y=791+113*(j%4),290+59*(j//4)
    place(deck[f'hot{j+1}'],x,y,105,42)
    place(deck[f'Cue {j+1} MIDI note'],x+11,y+42,84,16)
    ui.cuepad(j+1)
for j,key in enumerate(['play','stop','cue','set_cue','Hold-to-play CUE (experimental touch release)']):
    c=deck[key]
    place(c,28+j*102,566,94,56)
    button(c,94,56,['PLAY','STOP','CUE','SET CUE','HOLD CUE'][j],['#77e4bd','#ff8078','#efc686','#efc686','#efc686'][j])
place(deck['pitch_reset'],669,571,70,46)
ui.smallbtn('pitch_reset','RESET',70,46)
place(deck['rpm33'],541,571,58,46)
place(deck['rpm45'],605,571,58,46)
for page in ['PATS','BANK B','BANK C','BANK D','M7G']:
    controls=[c for c in tabs[page] if c['bounds']['acceptsHWFocus']=='Yes']
    for c in controls:
        x,y,w,h=box(c)
        assert x>=0 and y>=0 and x+w<=1280 and y+h<=628
    for c,d in combinations(controls,2):
        x,y,w,h=box(c);a,b,u,v=box(d)
        assert x+w<=a or a+u<=x or y+h<=b or b+v<=y,(page,box(c),box(d))
path.write_text(json.dumps(doc,indent=2)+'\n')
print('PASS 64 bank pads, eight main cues and five transport buttons. No overlapping touch controls.')
