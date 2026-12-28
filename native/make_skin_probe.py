#!/usr/bin/env python3
"""Generate an unverified MPC Skin SDK test page for large AbsoluteRotaryKnob inputs.

Only copy this skin onto MPC hardware *after* a safe functional plugin build;
this custom UI has not yet been tested on an MPC Live 3. The script generates
original raster panel graphics, not an excerpt of Scratch Deck artwork.
"""
from pathlib import Path
import json, math
from PIL import Image, ImageDraw, ImageFont, ImageFilter

DIR = Path(__file__).parent/'skin_probe'
DIR.mkdir(parents=True,exist_ok=True)
W,H=1280,628

def font(sz,bold=False):
    name='/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf' if bold else '/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'
    return ImageFont.truetype(name,sz)

def txt(d,xy,t,s=22,fill='#f0f5f6',bold=False):d.text(xy,t,font=font(s,bold),fill=fill)

def panel():
    im=Image.new('RGB',(W,H),'#10141c');d=ImageDraw.Draw(im)
    for y in range(H):
        c=int(13+y/H*12);d.line([(0,y),(W,y)],fill=(c,c+4,c+10))
    d.rounded_rectangle((16,9,W-16,H-10),24,fill='#161f28',outline='#354654',width=2)
    d.rounded_rectangle((27,22,645,605),19,fill='#090f15',outline='#35424a',width=2)
    d.rounded_rectangle((665,22,1250,605),19,fill='#18232d',outline='#455766',width=2)
    txt(d,(691,43),'DECK A  /  MONO SCRATCH',18,'#73e5ce',True)
    txt(d,(691,106),'GRAB the record, then turn the vinyl',16,'#a5bac6')
    txt(d,(691,143),'The rotating platter is a firmware test',15,'#d9a865')
    txt(d,(691,215),'CROSS FADER   /   CUT  —  OPEN',17,'#f4eff0',True)
    txt(d,(690,359),'SCRATCH SPEED',17,'#f4eff0',True)
    txt(d,(930,359),'PATTERN',17,'#f4eff0',True)
    txt(d,(695,476),'CUT CURVE',17,'#f4eff0',True)
    txt(d,(932,476),'REVERSE FADER',17,'#f4eff0',True)
    txt(d,(54,574),'TOUCH VINYL   •   ANGLE-TO-RATE',14,'#70e0c7',True)
    im.save(DIR/'vinyl_panel.png')

def vinyl():
    S=540
    rim=Image.new('RGBA',(S,S),(0,0,0,0));d=ImageDraw.Draw(rim)
    for r in range(268,224,-1):
        c=50+int((r%13)/13*42);d.ellipse((270-r,270-r,270+r,270+r),outline=(c,c+12,c+18,255),width=2)
    for angle in range(0,360,3):
        a=math.radians(angle);r=259
        x,y=270+math.cos(a)*r,270+math.sin(a)*r
        d.ellipse((x-2,y-2,x+2,y+2),fill='#c0c7c6')
    d.ellipse((30,30,510,510),fill='#080c12',outline='#717982',width=5)
    for r in range(233,80,-4):
        c=15+(r%21)
        d.ellipse((270-r,270-r,270+r,270+r),outline=(c,c+3,c+8,255),width=1)
    d.ellipse((171,171,369,369),fill='#b8433e',outline='#edd0ad',width=4)
    d.ellipse((183,183,357,357),fill='#172532',outline='#e56e5a',width=3)
    txt(d,(208,223),'VINYL',26,'#f2f2e9',True)
    txt(d,(194,258),'SCRATCH',22,'#f2f2e9',True)
    txt(d,(234,293),'G2',29,'#ff7468',True)
    d.ellipse((262,262,278,278),fill='#cbd2d5',outline='#707980')
    rim.save(DIR/'vinyl_record.png')
    ring=Image.new('RGBA',(S,S),(0,0,0,0));dr=ImageDraw.Draw(ring)
    dr.ellipse((12,12,S-12,S-12),outline='#647684',width=15)
    dr.ellipse((28,28,S-28,S-28),outline='#b3bcc2',width=3)
    ring.save(DIR/'vinyl_rim.png')

def button_art(label,on):
    im=Image.new('RGBA',(186,52),(0,0,0,0));d=ImageDraw.Draw(im)
    d.rounded_rectangle((2,3,183,48),12,fill='#22594f' if on else '#283641',outline='#71e9cc' if on else '#556772',width=2)
    bbox=d.textbbox((0,0),label,font=font(17,True));tw=bbox[2]-bbox[0]
    txt(d,((186-tw)/2,13),label,17,'#e3faf4' if on else '#c7d5d8',True)
    im.save(DIR/(label.lower().replace(' ','_')+('_on' if on else '_off')+'.png'))

panel();vinyl()
for b in ['GRAB RECORD','MOTOR ON','RPM 45','SHARP CUT','HAMSTER']:
    button_art(b,True);button_art(b,False)

BG={'version':1,'focussed':{'version':1,'colour':'ff151d24','image':'vinyl_panel.png'},'unfocussed':{'version':1,'colour':'ff151d24','image':'vinyl_panel.png'}}
BLANK={'version':1,'focussed':{'version':1,'colour':'0','image':''},'unfocussed':{'version':1,'colour':'0','image':''}}

def entry(name,typ,data,n,x,y,w,h):
    return {'version':2,'componentData':{'version':1,'name':name,'type':typ,'data':data},
            'handle remapping':{'version':1,'map':[]},
            'bounds':{'version':1,'acceptsHWFocus':'Yes','showWhenDataModelInvalid':'Show','whenVisible':'Always','boundsType':'Absolute','bounds':f'{x} {y} {w} {h}'}}

def knob(name,n,x,y,w,h,rot=False):
    if rot:
        data={'version':4,'knobType':'RotatingImage','foregroundImage':'vinyl_record.png','backgroundImage':'vinyl_rim.png','imageScale':1.0,'dragOrientation':'AbsoluteRotaryKnob','handleName':f'Parameter {n}'}
    else:
        data={'version':5,'knobType':'GenericLegacy','polarity':'UniPolar','dragOrientation':'Vertical','handleName':f'Parameter {n}'}
    return entry(name,'Knob',data,n,x,y,w,h)

def slider(name,n,x,y,w,h):
    return entry(name,'Slider',{'version':1,'handleName':f'Parameter {n}'},n,x,y,w,h)

def button(name,n,x,y,on='GRAB RECORD'):
    stem=on.lower().replace(' ','_')
    data={'version':2,'onImage':stem+'_on.png','offImage':stem+'_off.png','buttonId':1,'numButtonsInGroup':1,'handleName':f'Parameter {n}','gestureBehaviour':'Instant'}
    return entry(name,'Button',data,n,x,y,186,52)

pg1=[knob('Vinyl touch angle',12,56,29,540,540,True),
     button('Grab record toggle',5,701,83,'GRAB RECORD'),
     button('Motor toggle',2,1004,83,'MOTOR ON'),
     slider('Cut crossfader',7,700,249,467,76),
     knob('Manual scratch speed',6,727,375,132,110),
     knob('Scratch pattern',1,945,375,132,110),
     knob('Fader curve',8,727,495,132,100),
     button('Hamster fader',9,994,495,'HAMSTER')]
pg2=[knob('Pattern',1,60,72,200,200),knob('Tempo',10,328,72,200,200),knob('Motor pitch',4,596,72,200,200),knob('Record slot',0,865,72,200,200),
     slider('Crossfader',7,105,366,440,95),knob('RPM',3,645,370,145,145),knob('Scratch velocity',6,900,370,145,145)]

def tab(name,i,items):
    return {'version':1,'tabName':name,'fnKeyIndex':i,'fnKeySubIndex':0,
        'componentDefinition':{'version':2,'actions':[],'backgroundData':BG if i==0 else {'version':1,'focussed':{'version':1,'colour':'ff16222d','image':''},'unfocussed':{'version':1,'colour':'ff16222d','image':''}},
        'ignoreMousePresses':False,'disableCoarseDataWheel':False,'componentsData':items},
        'qlinkBoundsData':[]}

params=json.loads((DIR.parent/'params.json').read_text())
reps=[{'key':f'Parameter {i}','value':p['options']} for i,p in enumerate(params) if 'options' in p]
tui={'pageData':{'version':1,'componentDefinitions':{'version':2,'importFiles':[],'localComponentDefinitions':[]},
    'replacementStrings':reps,'info':{'version':1,'type':'CompleteDescription'},
    'tabs':[tab('VINYL',0,pg1),tab('PATTERNS',1,pg2)]}}
(DIR/'TUI.json').write_text(json.dumps(tui,indent=2)+'\n')
def qset(indices):return {f'Q-Link {i+1}':indices[i] if i<len(indices) else -1 for i in range(16)}
qlinks={'version':4,'info':{'version':1,'type':'CompleteDescription'},
        'Screen Mode Q-Links':{'version':4,'map':[{'Tab':i+1,'SubTab':1,'Bank Direction':'Row','Q-Links':qset(ids)} for i,ids in enumerate([[12,7,5,2,6,1,8,9,0,3,4,10,11],[1,10,4,0,7,3,6,8,9,5,11,12,2]])]},
        'Program Mode Q-Links':qset([7,6,5,1,0,2,3,4,8,9,10,11,12])}
(DIR/'Q-Links.json').write_text(json.dumps(qlinks,indent=2)+'\n')
print('Generated',DIR,'with',len(pg1),'main-page controls and',len(pg2),'pattern-page controls')
