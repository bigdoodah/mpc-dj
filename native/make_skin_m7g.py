#!/usr/bin/env python3
"""Original 1280x628 MPC skin inspired by the hardware layout of the SL-1200M7G.

No Technics trademarks, catalog photographs or branded artwork are included.
MPC gesture behavior and third-party TUI compatibility still require on-device testing.
"""
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont,ImageFilter
import math,json,random
D=Path(__file__).parent/'skin_m7g';D.mkdir(exist_ok=True)
W,H=1280,628
GOLD='#dcb45f';INK='#171819';ACCENT='#ffbd50'
font_path='/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'
bold_path='/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
def F(n,b=False):return ImageFont.truetype(bold_path if b else font_path,n)
def txt(d,xy,s,n=17,fg='#f7dfab',bold=False):d.text(xy,s,font=F(n,bold),fill=fg)
def rounded(d,box,rad,fill,outline=None,w=1):d.rounded_rectangle(box,rad,fill=fill,outline=outline,width=w)

CUE_X=(793,906,1019,1132)
CUE_Y=293
CUE_W,CUE_H=101,58
CUE_COLORS=('#ff6982','#68ddff','#6de1a7','#bca2ff')
LABEL_SIZE,LABEL_FRAMES=96,80
LABEL_BOUNDS=(183,187,222,222)
TAPE_BOUNDS=(60,64,468,468)

def base_deck():
    im=Image.new('RGBA',(W,H),(20,22,24,255));d=ImageDraw.Draw(im)
    for y in range(H):
        k=y/H;c=(23+int(k*7),24+int(k*8),27+int(k*8),255);d.line((0,y,W,y),fill=c)
    rounded(d,(12,12,742,614),15,'#b89648','#f5d588',4)
    # brushed metal texture
    random.seed(12)
    for y in range(19,610,2):
        shade=random.randint(-9,9);c=(max(0,202+shade),max(0,168+shade),max(0,95+shade),150)
        d.line((21,y,734,y),fill=c,width=1)
    rounded(d,(758,12,1267,614),16,'#11191c','#87672e',3)
    rounded(d,(775,29,1250,100),9,'#20262a','#775b38',2)
    txt(d,(796,37),'MPC DJ',25,'#f5d28d',True)
    txt(d,(1070,44),'AUTO REC 0.6.1',15,'#f2c55b',True)
    txt(d,(799,74),'VIRTUAL VINYL / CUE / LIVE CUTS',11,'#aaa39a')
    # Platter well, strobe dots drawn on platter itself
    d.ellipse((27,32,570,575),fill='#64502a',outline='#f2d084',width=4)
    txt(d,(39,21),'DIRECT DRIVE',11,'#282520',True)
    # Power and start-stop controls at front left
    rounded(d,(42,541,177,603),9,'#806837','#f0d18e',2)
    txt(d,(64,552),'TRANSPORT',12,'#211d13',True)
    d.ellipse((55,550,103,598),fill='#baab88',outline='#2b2b2b',width=3)
    d.ellipse((64,559,94,589),fill='#2e2e2e',outline='#f0e3ba',width=2)
    pass  # Hardware buttons are drawn as separate MPC touch components
    # tonearm and pitch tracks
    d.ellipse((583,70,695,182),fill='#a17d3d',outline='#fbe3a2',width=5)
    d.ellipse((599,86,679,166),fill='#30363c',outline='#e9ce95',width=4)
    d.ellipse((623,109,656,142),fill='#9a8c68',outline='#251f14',width=2)
    txt(d,(602,189),'S-ARM / CUE',11,'#30291b',True)
    rounded(d,(645,265,704,521),6,'#a88b50','#f7d995',2)
    d.line((676,295,676,485),fill='#302d2a',width=7)
    for y,n in [(290,'+8'),(380,'0'),(478,'-8')]:txt(d,(651,y),n,12,'#2e271b',True)
    txt(d,(635,529),'PITCH ADJ',11,'#2d2719',True)
    txt(d,(645,573),'RESET',11,'#262217',True)
    # Reduced performance deck. Settings, reverse fader and tempo editing live
    # on CUTS; no overlapping touch controls above the waveform or fader.
    txt(d,(793,116),'SAMPLE  /  SLOT',12,'#bdc3c7',True)
    rounded(d,(793,136,1231,182),7,'#0c1316','#5a646a',2)
    # The editable waveform now lives ONLY on the dedicated WAVE tab.
    # Keep the main page clear for live platter work and cutting.
    txt(d,(799,209),'BANK A  /  PERFORMANCE PADS',15,'#e5ebef',True)
    txt(d,(799,242),'13 TECHNIQUES  •  NOTE ON / NOTE OFF',12,'#a9b8c2',True)
    txt(d,(793,385),'CURRENT TECHNIQUE',13,'#dde4e8',True)
    txt(d,(793,268),'HOT CUES   /   ARM TO STORE',11,'#dde4e8',True)
    txt(d,(797,473),'CROSSFADER   /   TOUCH ANYWHERE TO CUT',12,'#e1e6ea',True)
    rounded(d,(793,504,1232,563),10,'#151b1f','#8e9a9f',2)
    rounded(d,(811,528,1213,539),5,'#30383c','#71828b',1)
    txt(d,(801,581),'SC1000  •  DRAG THE GROOVES',12,'#a9b5bc',True)
    im.convert('RGB').save(D/'deck_panel.png')

def platter():
    S=532;im=Image.new('RGBA',(S,S),(0,0,0,0));d=ImageDraw.Draw(im)
    d.ellipse((2,2,S-3,S-3),fill='#141515',outline='#202020',width=3)
    for r in range(260,231,-2):d.ellipse((266-r,266-r,266+r,266+r),outline=(155+(r%17),158+(r%13),150+(r%11),255),width=1)
    for a in range(0,360,2):
        th=math.radians(a)
        for rad in [241,247,253,259]:
            x=266+rad*math.cos(th);y=266+rad*math.sin(th);d.ellipse((x-1,y-1,x+1,y+1),fill='#cabfa7')
    d.ellipse((26,26,506,506),fill='#090909',outline='#4a4b43',width=4)
    for r in range(238,85,-3):
        shade=12+(r%21);d.ellipse((266-r,266-r,266+r,266+r),outline=(shade,shade,shade,255),width=1)
    # The symmetric grooves are static. The label and offset cue tape rotate.
    im.save(D/'record_base.png')
    side=LABEL_BOUNDS[2]
    label=Image.new('RGBA',(side,side),(0,0,0,0));d=ImageDraw.Draw(label)
    box=(2,2,side-3,side-3)
    d.ellipse(box,fill='#f3f0e8',outline='#11191e',width=5)
    d.pieslice((7,7,side-8,side-8),180,360,fill='#ff516e')
    d.ellipse((9,9,side-10,side-10),outline='#6e3447',width=2)
    d.rounded_rectangle((101,13,121,36),radius=7,fill='#f8f6ef')
    d.line((38,111,183,111),fill='#162328',width=3)
    d.text((111,68),'MPC DJ',font=F(36,True),fill='#151d23',anchor='mm')
    d.text((111,139),'SCRATCH DECK',font=F(17,True),fill='#151d23',anchor='mm')
    d.text((111,177),'S I D E   A',font=F(16,True),fill='#3c4446',anchor='mm')
    d.ellipse((104,104,118,118),fill='#e2e7ea',outline='#152127',width=2)
    label.save(D/'record_label.png')
    im.alpha_composite(label,((S-side)//2,(S-side)//2))
    # Follow the center label with marks far out on the vinyl. This is
    # cue tape and etched trim, not a pretend sample waveform.
    width=TAPE_BOUNDS[2]
    tape=Image.new('RGBA',(width,width),(0,0,0,0));g=ImageDraw.Draw(tape)
    c=width//2
    g.arc((22,22,width-22,width-22),-83,-43,fill='#ed5369',width=10)
    g.arc((35,35,width-35,width-35),100,148,fill='#477584',width=8)
    g.arc((55,55,width-55,width-55),202,238,fill='#653547',width=7)
    g.rounded_rectangle((c-11,18,c+11,97),radius=5,fill='#f8f4eb')
    g.rounded_rectangle((c-9,21,c+9,47),radius=4,fill='#ff516e')
    tape.save(D/'record_tape.png')
    im.alpha_composite(tape,((S-width)//2,(S-width)//2))
    im.save(D/'record.png')

def arm():
    im=Image.new('RGBA',(260,380),(0,0,0,0));d=ImageDraw.Draw(im)
    # S-shaped gold tonearm; noninteractive visual overlay
    points=[(198,17),(188,45),(170,77),(153,110),(146,140),(144,173),(137,206),(124,236),(105,263),(83,284),(70,303),(65,325)]
    d.line(points,fill='#312c22',width=14,joint='curve')
    d.line(points,fill='#f2d182',width=9,joint='curve')
    d.line([(p[0]-1,p[1]-1) for p in points],fill='#fff0bb',width=3,joint='curve')
    d.ellipse((177,0,219,44),fill='#c8aa5c',outline='#4a402a',width=4)
    d.ellipse((187,10,208,31),fill='#30363c')
    d.polygon([(52,318),(77,333),(69,350),(43,335)],fill='#302f2b')
    d.polygon([(57,320),(78,331),(75,338),(52,326)],fill='#f1d597')
    im.save(D/'arm.png')

def smallbtn(key,label,w=108,h=52):
    for active in (False,True):
        im=Image.new('RGBA',(w,h),(0,0,0,0));d=ImageDraw.Draw(im)
        rounded(d,(2,3,w-3,h-4),8,'#902632' if active else '#273036','#f04b5a' if active else '#6b573d',2)
        fs=11 if len(label)>8 else 13
        tw=d.textbbox((0,0),label,font=F(fs,True))[2];txt(d,((w-tw)//2,(h-fs-2)//2),label,fs,'#f9f9f9' if active else '#e0caa0',True)
        im.save(D/f'{key}_{"on" if active else "off"}.png')

def cuepad(i):
    accent=CUE_COLORS[i-1]
    for active in (False,True):
        plate=Image.new('RGBA',(CUE_W,CUE_H),(0,0,0,0));d=ImageDraw.Draw(plate)
        rounded(d,(0,3,CUE_W-1,CUE_H-1),10,'#121b20')
        rounded(d,(1,0,CUE_W-2,CUE_H-5),9,accent if active else '#222e36',accent,2)
        d.rounded_rectangle((12,9,34,12),2,fill='#19252c' if active else accent)
        d.text((CUE_W//2,31),f'CUE {i}',font=F(20,True),
               fill='#151d23' if active else '#f3f5f7',anchor='mm')
        plate.save(D/f"hot{i}_{'on' if active else 'off'}.png")

def patterns_panel():
    im=Image.new('RGB',(W,H),'#141b1e');d=ImageDraw.Draw(im)
    rounded(d,(13,12,1267,613),15,'#182126','#aab7be',3)
    rounded(d,(28,24,1250,94),9,'#292e33','#b6bec2',2)
    txt(d,(49,35),'MPC DJ   /   BANK A PERFORMANCE',25,'#f0f2f3',True)
    txt(d,(50,76),'A01–A13 one-shot scratches  •  A14 CUT  •  A15 cue  •  A16 hold cue',13,'#c2ccd2')
    txt(d,(49,107),'ONE SCRATCH PER PRESS   •   TAP AGAIN TO RESTART   •   HOLDING DOES NOT LOOP',15,'#dde3e7',True)
    txt(d,(48,552),'MOD WHEEL',17,'#ebeff2',True)
    txt(d,(699,556),'NOTE ASSIGNMENTS: OPEN PATS > LEARN',13,'#b7c3cc',True)
    im.save(D/'patterns_panel.png')

def learn_panel():
    im=Image.new('RGB',(W,H),'#161e22');d=ImageDraw.Draw(im)
    rounded(d,(14,13,1266,612),16,'#1c252b','#aebdc6',3)
    rounded(d,(29,24,1251,113),10,'#29343a','#8999a1',2)
    txt(d,(51,36),'BANK A  /  MIDI NOTE LEARN',27,'#f3f5f6',True)
    txt(d,(52,78),'Stay on Pad Perform > Notes. Press physical A01 ... A16, one at a time.',16,'#c6d3db')
    txt(d,(48,139),'STEP / STATUS',16,'#cbd8de',True)
    rounded(d,(44,166,1237,216),10,'#10181d','#6d8b9c',2)
    txt(d,(46,225),'CAPTURED MIDI NOTES  /  PHYSICAL PAD ORDER',13,'#b2c3cd',True)
    for row in range(4):
        for col in range(4):
            x=47+col*303; y=251+row*68
            rounded(d,(x,y,x+278,y+58),8,'#26343d','#7e929c',2)
    im.save(D/'learn_panel.png')

def bigpad(key,label,w=283,h=81):
    for on in (False,True):
        im=Image.new('RGBA',(w,h),(0,0,0,0));d=ImageDraw.Draw(im)
        rounded(d,(2,3,w-3,h-4),10,'#9b2435' if on else '#242d34',
                '#f36a73' if on else '#91a0a9',2)
        txt(d,(18,17),label,20,'#fff' if on else '#e5eaee',True)
        txt(d,(18,50),'RETURN TO MANUAL' if label=='MANUAL' else 'ONE SCRATCH PER PRESS',11,'#ffe2e4' if on else '#a9b9c3')
        im.save(D/f'{key}_{"on" if on else "off"}.png')

def bankpad(key,num,label,w=283,h=81):
    # Styled to match the 4x4 hardware pad arrangement, with note and function.
    for on in (False,True):
        im=Image.new('RGBA',(w,h),(0,0,0,0));d=ImageDraw.Draw(im)
        rounded(d,(2,2,w-3,h-3),11,'#812e3d' if on else '#26323a',
                '#e86673' if on else '#84959e',2)
        txt(d,(14,9),f'A{num:02d}  •  MIDI LEARN',12,'#ffa6a9' if on else '#c5d0d6',True)
        fs=19 if len(label)<11 else 16
        txt(d,(15,29),label,fs,'#ffffff' if on else '#e7ebee',True)
        txt(d,(15,62),'HOLD TO MUTE' if num==14 else ('ONE SHOT' if num<=13 else ('HOLD / RELEASE' if num==16 else 'INSTANT')),10,'#f6c6c9' if on else '#aab9c2')
        im.save(D/f'{key}_{"on" if on else "off"}.png')

def holdbtn(name,pid,x,y,w,h,key):
    return ent(name,'Button',{'version':2,'onImage':key+'_on.png','offImage':key+'_off.png',
        'buttonId':1,'numButtonsInGroup':1,
        'handleName':f'ResetOnGestureEnd/Parameter {pid}','gestureBehaviour':'Hold'},x,y,w,h)

def browser_panel():
    im=Image.new('RGB',(W,H),'#15191e');d=ImageDraw.Draw(im)
    rounded(d,(14,14,1266,613),14,'#20262c','#48535e',2)
    rounded(d,(32,29,1248,94),8,'#171c22','#45515c',2)
    txt(d,(51,48),'MPC DJ  /  IMPORT',25,'#eef2f6',True)
    rounded(d,(33,111,278,521),8,'#151a20','#4a5663',2)
    txt(d,(52,126),'PLACES',20,'#f1f4f8',True)
    rounded(d,(296,111,1248,160),6,'#12171c','#4a5663',2)
    for row in range(6):
        y=168+row*52
        rounded(d,(296,y,1248,y+47),6,'#27313b' if row%2==0 else '#212a33','#495763',1)
    txt(d,(306,487),'Tap a folder to open it. Select a file, then Audition or Load.',15,'#c5d0da')
    rounded(d,(33,534,1248,597),8,'#151a20','#4a5663',2)
    im.save(D/'browser_panel.png')

def wave_panel():
    im=Image.new('RGB',(W,H),'#111719');d=ImageDraw.Draw(im)
    rounded(d,(14,13,1264,615),17,'#182125','#899298',3)
    rounded(d,(29,28,1248,111),9,'#242b30','#bfc5ca',2)
    txt(d,(49,39),'MPC DJ  /  WAVEFORM SCRATCH',25,'#edf0f2',True)
    txt(d,(51,78),'Drag the waveform left / right to position and scratch the real loaded sample.',13,'#bbc3c8')
    rounded(d,(48,137,1232,486),10,'#111517','#65727b',2)
    d.line((76,320,1202,320),fill='#36414a',width=2)
    txt(d,(67,503),'SAMPLE',15,'#e4e8eb',True)
    txt(d,(67,565),'SAMPLE POSITION',14,'#e4e8eb',True)
    txt(d,(1030,570),'CC 24   •   START / END',14,'#d5dbe0',True)
    im.save(D/'wave_panel.png')

def cuts_panel():
    im=Image.new('RGB',(W,H),'#151b1d');d=ImageDraw.Draw(im)
    rounded(d,(15,14,1265,612),18,'#182225','#897146',3)
    rounded(d,(29,28,1250,112),10,'#2b2820','#b49355',2)
    txt(d,(49,45),'MPC DJ  /  TECHNIQUES & CONTROL',24,'#ffe0a3',True)
    txt(d,(50,84),'Choose scratch pattern, cue slot, and fine-tune the crossfader',13,'#cfb786')
    for row in range(3):
        for col in range(4):
            x=37+col*303;y=143+row*176
            rounded(d,(x,y,x+255,y+153),11,'#1f292a','#544b37',2)
    im.save(D/'cuts_panel.png')

def bank_panel():
    im=Image.new('RGB',(W,H),'#12181b');d=ImageDraw.Draw(im)
    rounded(d,(14,14,1264,614),16,'#182327','#98783a',3)
    rounded(d,(29,30,1244,117),12,'#292823','#b69354',2)
    txt(d,(51,42),'MPC DJ  /  PROJECT BANKS',25,'#f8d58c',True)
    txt(d,(52,87),'Pack sample files for project recall and backup',13,'#d1b88e')
    rounded(d,(47,157,433,537),18,'#222c30','#7e6233',2)
    rounded(d,(453,157,1231,537),18,'#202a2e','#7e6233',2)
    txt(d,(72,183),'BANK NUMBER 01 - 16',18,'#f7d796',True)
    txt(d,(479,178),'PACK / RESTORE',17,'#f7d796',True)
    txt(d,(476,286),'PACK BANK copies all loaded source files.',17,'#dec7a0')
    txt(d,(476,324),'LOAD BANK restores the selected bank to 8 slots.',16,'#dec7a0')
    txt(d,(477,371),'MPC project saves paths and settings, not audio.',15,'#ebb680',True)
    txt(d,(477,407),'Copy the Banks folder when moving projects.',15,'#e0c59c')
    txt(d,(62,557),'KEY 37 GEN 2  •  BACKUP YOUR PROJECTS BEFORE TESTING',15,'#c6a66c',True)
    im.save(D/'bank_panel.png')

def blank_bg(img):
    return {'version':1,'focussed':{'version':1,'colour':'ff131819','image':img},'unfocussed':{'version':1,'colour':'ff131819','image':img}}
def ent(name,typ,data,x,y,w,h,focus='Yes'):
    return {'version':2,'componentData':{'version':1,'name':name,'type':typ,'data':data},
       'handle remapping':{'version':1,'map':[]},'bounds':{'version':1,'acceptsHWFocus':focus,'showWhenDataModelInvalid':'Show','whenVisible':'Always','boundsType':'Absolute','bounds':f'{x} {y} {w} {h}'}}
def btn(label,pid,x,y,w=108,h=52,key=None,group=1,index=1):
    k=key or ('btn'+str(pid))
    return ent(k,'Button',{'version':2,'onImage':k+'_on.png','offImage':k+'_off.png','buttonId':index,'numButtonsInGroup':group,'handleName':f'Parameter {pid}','gestureBehaviour':'Instant'},x,y,w,h)
def value(n,x,y,w,h,name='value',font_size=18,colour='fff3d7ae'):
    return ent(name,'Label',{'version':1,'textStyle':{'version':1,'font':{'version':1,'name':'Roboto','style':'SemiBold','height':font_size},'colour':colour,'justification':'left verticallyCentred','case':'Original'},'type':'Value','handleName':f'Parameter {n}'},x,y,w,h,focus='No')
def knb(name,n,x,y,w,h,abs_angle=False):
    if abs_angle:
        data={'version':4,'knobType':'RotatingImage','foregroundImage':'record.png','backgroundImage':'','imageScale':1.0,'dragOrientation':'AbsoluteRotaryKnob','handleName':f'Parameter {n}'}
    else:data={'version':5,'knobType':'GenericLegacy','polarity':'UniPolar','dragOrientation':'Vertical','handleName':f'Parameter {n}'}
    return ent(name,'Knob',data,x,y,w,h)
def img(name,p,x,y,w,h):
    return ent(name,'Image',{'version':2,'imageType':'Regular','colour':'0','image':p},x,y,w,h,'No')
def slider(name,pid,x,y,w,h,vertical=False):
    return ent(name,'Slider',{'version':2,'sliderType':'ColourBar','direction':'Vertical' if vertical else 'Horizontal','backgroundColour':'ff212526','outlineColour':'ffa78e58','valueColour':'ffe1ba5b','isBipolar':False,'handleName':f'Parameter {pid}'},x,y,w,h)

def film(name,param,filename,x,y,w,h,frames):
    return ent(name,'Image',{'version':2,'imageType':'FilmStrip','colour':'0','image':filename,
       'numFrames':frames,'handleName':f'Parameter {param}'},x,y,w,h,'No')

def record_film(name,filename,bounds):
    # Legacy renderer only for TEST comparison. On hardware it draws frames
    # at native size, so keep it off the live disc.
    return ent(name,'Knob',{'version':2,'knobType':'FilmStrip',
       'filmStrip':filename,'numFrames':LABEL_FRAMES,'invert':False,'handleName':'Parameter 46'},
       *bounds,focus='No')

def scrub(name,param,x,y,w,h,cap):
    return ent(name,'Slider',{'version':4,'sliderType':'TrackAndThumb',
       'direction':'Horizontal','thumbImage':cap,'thumbTrackVisible':False,
       'revealedImage':'','revealType':'Normal','handleName':f'Parameter {param}'},x,y,w,h)

def create_wave_assets():
    # Both sprite sheets use the original engine's 80-frame mapping.
    # The center stays sharp because it is rasterized separately.
    res,frames=LABEL_SIZE,LABEL_FRAMES
    for asset,strip in [('record_label.png','spin_strip.png'),('record_tape.png','tape_strip.png')]:
        source=Image.open(D/asset).convert('RGBA')
        tall=Image.new('RGBA',(res,res*frames),(0,0,0,0))
        for f in range(frames):
            frame=source.rotate(-360*f/frames,resample=Image.Resampling.BICUBIC)
            tall.paste(frame.resize((res,res),Image.Resampling.LANCZOS),(0,res*f))
        tall.save(D/strip,optimize=True)
    Image.open(D/'record.png').resize((236,236),Image.Resampling.LANCZOS).save(D/'record_small.png')
    puck=Image.new('RGBA',(24,24),(0,0,0,0));pd=ImageDraw.Draw(puck)
    pd.ellipse((2,2,21,21),fill=(221,54,62,70),outline=(254,105,112,200),width=2)
    puck.save(D/'touch_puck.png')
    # Wide XYPad thumb. Its X coordinate is the actual fader parameter,
    # so a finger tap jumps immediately to the touched horizontal position.
    cap=Image.new('RGBA',(40,52),(0,0,0,0));cd=ImageDraw.Draw(cap)
    cd.rounded_rectangle((3,3,36,48),5,fill='#c7cfd3',outline='#242a2e',width=3)
    cd.line((13,13,13,40),fill='#77858f',width=2)
    cd.line((26,13,26,40),fill='#f4f6f7',width=2)
    cap.save(D/'crossfader_cap.png')
    # One filmstrip supplies the active pattern highlight. The 8 transparent
    # touch buttons on top each send a distinct momentary trigger. Distinct
    # triggers let the same selected pattern be tapped again to return Manual.
    grid=Image.new('RGBA',(439,115*14),(0,0,0,0))
    for selected in range(14):
        frame=Image.new('RGBA',(439,115),(0,0,0,0))
        for i in range(8):
            image=Image.open(D/(f'pat{i}_'+('on' if i==selected else 'off')+'.png')).convert('RGBA')
            frame.alpha_composite(image,((i%4)*113,(i//4)*62))
        grid.alpha_composite(frame,(0,selected*115))
    grid.save(D/'pattern_grid.png')
    # A low but nonzero alpha is needed for the MPC skin to register touches.
    tap=Image.new('RGBA',(100,51),(4,4,4,3))
    
    for i in range(8):
        tap.save(D/f'pattern_touch{i}_on.png');tap.save(D/f'pattern_touch{i}_off.png')
    # Each waveform segment is actual amplitude data from the loaded audio,
    # quantized to one of 24 filmstrip frames. No generic fake waveform.
    for kind,w,h in [('tiny',15,32),('full',40,264)]:
        sheet=Image.new('RGBA',(w,h*24),(0,0,0,0))
        for f in range(24):
            im=Image.new('RGBA',(w,h),(0,0,0,0));d=ImageDraw.Draw(im)
            amp=f/23
            band=max(0,int((h-5)*amp*.48))
            if band:
                middle=h//2
                d.rounded_rectangle((2,middle-band,w-3,middle+band),max(1,w//4),fill='#d1d7dc',outline='#9ca9b1',width=1)
            else:d.line((3,h//2,w-3,h//2),fill='#475157',width=1)
            sheet.paste(im,(0,h*f))
        sheet.save(D/f'wavebar_{kind}.png',optimize=True)
    for kind,h in [('tiny',35),('full',280)]:
        cursor=Image.new('RGBA',(10,h),(0,0,0,0));cd=ImageDraw.Draw(cursor)
        cd.rounded_rectangle((3,0,6,h-1),2,fill='#f14954')
        cursor.save(D/f'cursor_{kind}.png')

def refresh_preview_wave():
    bg=Image.open(D/'deck_panel.png').convert('RGBA')
    bg.alpha_composite(Image.open(D/'record_base.png').convert('RGBA'),(28,32))
    for asset,bounds in [('tape_strip.png',TAPE_BOUNDS),('spin_strip.png',LABEL_BOUNDS)]:
        frame=Image.open(D/asset).convert('RGBA').crop((0,0,LABEL_SIZE,LABEL_SIZE))
        bg.alpha_composite(frame.resize(bounds[2:],Image.Resampling.BICUBIC),bounds[:2])
    bg.alpha_composite(Image.open(D/'arm.png'),(487,76))
    for key,x,y in [('play',42,548),('stop',140,548),('cue',239,548),('set_cue',337,548),('hold_cue',436,548),('rpm33',541,550),('rpm45',605,550)]:
        bg.alpha_composite(Image.open(D/(f'{key}_'+('on' if key in ('play','rpm33') else 'off')+'.png')),(x,y))
    draw=ImageDraw.Draw(bg)
    txt(draw,(809,144),'NO SAMPLE LOADED',18,'#e9eef1',True)
    bg.alpha_composite(Image.open(D/'modscratch_on.png'),(1050,103))
    bg.alpha_composite(Image.open(D/'modfader_off.png'),(1138,103))
    bg.alpha_composite(Image.open(D/'crossfader_cap.png'),(1178,506))
    txt(draw,(1148,581),'100 BPM',14,'#e9eef1',True)
    bg.alpha_composite(Image.open(D/'hot_store_off.png'),(1147,250))
    for i,x in enumerate(CUE_X,1):
        bg.alpha_composite(Image.open(D/f'hot{i}_off.png'),(x,CUE_Y))
        txt(draw,(x+17,CUE_Y+CUE_H+5),f'MIDI {59+i}',14,'#d5dfe5',True)
    txt(draw,(806,416),'Manual',24,'#f4eee1',True)
    # Unloaded wav bars remain empty: do not mislead with a fake sample.
    bg.convert('RGB').save(D/'preview_m7g.png')
    full=Image.open(D/'wave_panel.png').convert('RGBA')
    strip=Image.open(D/'wavebar_full.png')
    examples=[.2,.33,.55,.64,.85,.62,.48,.26,.78,.58,.4,.2,.11,.44,.68,.95,.72,.40,.25,.6,.8,.55,.32,.15]
    for i,a in enumerate(examples):
        ix=int(round(a*23));full.alpha_composite(strip.crop((0,264*ix,40,264*(ix+1))),(91+i*45,178))
    cd=ImageDraw.Draw(full)
    cd.text((79,142),'WAVE PAGE EXAMPLE — REAL SAMPLE BARS APPEAR AFTER LOADING AUDIO',font=F(12),fill='#aebbc3')
    full.convert('RGB').save(D/'preview_wave.png')
    pane=Image.open(D/'patterns_panel.png').convert('RGBA')
    for row in range(4):
        for col in range(4):
            pad_no=(3-row)*4+col+1
            x=36+col*304;y=133+row*100
            pane.alpha_composite(Image.open(D/f'bankpad{pad_no:02d}_off.png'),(x,y))
    pane.alpha_composite(Image.open(D/'modscratch_on.png'),(255,552))
    pane.alpha_composite(Image.open(D/'modfader_off.png'),(379,552))
    pane.convert('RGB').save(D/'preview_patterns.png')

def make():
    base_deck();platter();arm();browser_panel();cuts_panel();bank_panel();wave_panel();patterns_panel();learn_panel()
    patterns=['MANUAL','BABY','FORWARD','CHIRP','TRANSFORM','FLARE','CRAB','TEAR']
    for i,label in enumerate(patterns):smallbtn(f'pat{i}',label,100,51)
    extra=['MANUAL','BABY','FORWARD','CHIRP','TRANSFORM','FLARE','CRAB','TEAR',
           'STAB','REVERSE STAB','2-CLICK FLARE','ORBIT','BOOMERANG','SCRIBBLE']
    for i,label in enumerate(extra):bigpad(f'bigpat{i}',label)
    bank_labels=['Baby','Forward','Chirp','Transform','Flare','Crab','Tear','Stab','Reverse Stab',
                 '2-Click Flare','Orbit','Boomerang','Scribble','CUT','CUE','HOLD CUE']
    for pad_no,label in enumerate(bank_labels,1):
        bankpad(f'bankpad{pad_no:02d}',pad_no,label)

    for key,label,w,h in [('modscratch','MOD SCR',80,34),('modfader','MOD FDR',80,34),('set_cue','SET CUE',90,50),('hold_cue','HOLD CUE',90,50),('hot_store','ARM',84,38),('src3','RECENT',119,50),('motor','START/STOP',102,50),('play','PLAY',100,50),('stop','STOP',100,50),('cue','CUE',100,50),('test_tap','TEST TAP',195,62),('rpm33','33',58,46),('rpm45','45',58,46),('rpm78','78',58,46),('pitch_reset','RESET',70,40),('touch','GRAB',99,44),('curve','CUT CURVE',100,46),('hamster','HAMSTER',100,46),('up','UP',93,43),('open','OPEN',93,43),('prev','PREV',93,43),('next','NEXT',93,43),('load','LOAD',180,49),('src0','SAMPLES',119,50),('src1','INTERNAL',119,50),('src2','USB / SD',119,50),('row','',928,37),('pack','PACK BANK',240,84),('recall','LOAD BANK',240,84),('learn_start','START LEARN',170,54),('learn_cancel','CANCEL',148,54),('learn_reset','RESET MAP',170,54),('cutlearn','LEARN CUT',170,50),('cutcancel','CANCEL CUT',148,50),('cutreset','RESET CUT',170,50),('testcut','TEST CUT',160,43)]:smallbtn(key,label,w,h)
    for i in range(1,5):cuepad(i)
    # Selection strip uses the real row state, separate from the tap target.
    rows=Image.new('RGBA',(952,47*2),(0,0,0,0))
    active=Image.new('RGBA',(952,47),(0,0,0,0))
    draw=ImageDraw.Draw(active)
    rounded(draw,(1,1,950,45),6,(145,36,41,156),(239,84,87,255),2)
    rows.paste(active,(0,47))
    rows.save(D/'import_selection.png')
    for active in (False,True):
        Image.new('RGBA',(952,47),(0,0,0,0)).save(D/('row_on.png' if active else 'row_off.png'))
    for key,text,w,h in [
        ('src0','SAMPLES',202,46),('src1','INTERNAL',202,46),('src2','USB / SD',202,46),
        ('src3','RECENT',202,46),('import_favorite','FAVORITE',202,46),('import_pin','PIN FOLDER',202,46),
        ('import_aud','AUDITION',175,43),('import_stop','STOP PREVIEW',176,43),
        ('import_load','LOAD TO PLATTER',223,43)]:
        smallbtn(key,text,w,h)
    FADER_Y="Fixed/displayRange 0 1 valueRange 0 1 fineIncrement 0.01 coarseIncrement 0.1 defaultValue 0.5 displayString 'Mid' name 'Mid' value 0.5"
    main=[img('MPC DJ vinyl grooves','record_base.png',28,32,532,532),
      film('WAV-synced cue marks',46,'tape_strip.png',*TAPE_BOUNDS,LABEL_FRAMES),
      film('WAV-synced MPC DJ record',46,'spin_strip.png',*LABEL_BOUNDS,LABEL_FRAMES),
      img('Silver S-shaped tonearm','arm.png',487,76,260,380),
      ent('Vinyl XY scratch surface','XYPad',{'version':1,'xPositionHandle':'ResetOnGestureEnd/Parameter 48',
          'yPositionHandle':'ResetOnGestureEnd/Parameter 49','image':'touch_puck.png'},28,32,532,532),
      btn('Mod wheel scratches',96,1050,103,80,34,'modscratch',2,0),
      btn('Mod wheel crossfades',96,1138,103,80,34,'modfader',2,1),
      btn('PLAY',36,42,548,90,50,'play',2,1),
      btn('STOP',37,140,548,90,50,'stop',2,1),
      btn('CUE (return to marked point)',11,239,548,90,50,'cue',2,1),
      btn('SET CUE',82,337,548,90,50,'set_cue',2,1),
      ent('Hold-to-play CUE (experimental touch release)','Button',
          {'version':2,'onImage':'hold_cue_on.png','offImage':'hold_cue_off.png',
           'buttonId':1,'numButtonsInGroup':2,
           'handleName':'ResetOnGestureEnd/Parameter 83','gestureBehaviour':'Hold'},
          436,548,90,50),
      btn('33 RPM',3,541,550,58,46,'rpm33',3,0),
      btn('45 RPM',3,605,550,58,46,'rpm45',3,1),
      slider('Pitch slider',4,651,308,47,191,True),
      btn('Reset pitch',30,663,576,70,40,'pitch_reset'),
      value(31,810,142,405,31,'Loaded sample name',19),
      value(97,806,406,400,53,'Active scratch technique',25),
      btn('HOT STORE armed',84,1147,250,84,38,'hot_store',2,1),
      *[btn(f'CUE {i}',84+i,x,CUE_Y,CUE_W,CUE_H,f'hot{i}',2,1) for i,x in enumerate(CUE_X,1)],
      *[value(151+i,x+17,CUE_Y+CUE_H,84,27,f'Cue {i} MIDI note',14,'ffd5dfe5')
        for i,x in enumerate(CUE_X,1)],
      ent('Instant-position touch crossfader','XYPad',{'version':1,
           'xPositionHandle':'Parameter 7','yPositionHandle':FADER_Y,
           'image':'crossfader_cap.png'},795,501,435,65),
      value(10,1153,578,78,30,'Tempo display',15),
      value(89,799,574,329,30,'Cue status',13),
    ]
    # Pattern pads intentionally omitted from main M7G deck.
    # All technique pads are grouped on the dedicated PATS page and on BANK A.
    # Other controls, including fader curve and sample slot, on a dedicated second page.
    scratch=[btn('Cue from CUTS',11,1070,523,100,50,'cue',2,1)]
    for i,key in [(0,'slot'),(1,'pattern'),(2,'motor'),(3,'rpm'),(4,'pitch'),(5,'touch'),(6,'scratch'),(7,'fader'),(8,'curve'),(9,'hamster'),(10,'tempo')]:
        scratch.append(knb(key,i,40+(i%4)*303,57+(i//4)*176,240,149))
    # Dedicated 4x4 PATS page mirrors MPC BANK A hardware orientation:
    # Top row A13..A16; bottom row A01..A04.
    expanded=[]
    bank_labels=['Baby','Forward','Chirp','Transform','Flare','Crab','Tear','Stab',
                 'Reverse Stab','2-Click Flare','Orbit','Boomerang','Scribble',
                 'CUT','CUE','HOLD CUE']
    for row in range(4):
        for col in range(4):
            pad_no=(3-row)*4+col+1
            x=36+col*304; y=133+row*100
            key=f'bankpad{pad_no:02d}'
            label=bank_labels[pad_no-1]
            if pad_no<=13:
                pid=74+pad_no if pad_no<=7 else 111+pad_no-8
                expanded.append(btn(f'Bank A pad {pad_no:02d} {label}',pid,x,y,283,81,key,2,1))
            elif pad_no==14:
                expanded.append(btn('Bank A pad 14 CUT (touch toggles)',139,x,y,283,81,key,1,1))
            elif pad_no==15:
                expanded.append(btn('Bank A pad 15 CUE',11,x,y,283,81,key,2,1))
            else:
                expanded.append(ent('Bank A pad 16 HOLD CUE (touch release experimental)','Button',
                  {'version':2,'onImage':key+'_on.png','offImage':key+'_off.png',
                   'buttonId':1,'numButtonsInGroup':2,
                   'handleName':'ResetOnGestureEnd/Parameter 83','gestureBehaviour':'Hold'},
                   x,y,283,81))
    expanded.extend([
        btn('Mod wheel controls scratch',96,255,552,112,42,'modscratch',2,0),
        btn('Mod wheel controls fader',96,379,552,112,42,'modfader',2,1),
        value(97,511,558,207,35,'Current technique',17)
    ])
    # Third subpage of PATS is a separate performance-safe MIDI calibration
    # screen; the existing 4x4 scratch pad layout remains unchanged.
    learn=[value(122,62,175,1120,37,'MIDI learn status',28,'fff3f6f8'),
           btn('Capture 16 physical Bank A pads',119,45,570,170,54,'learn_start',2,1),
           btn('Cancel without changing map',120,240,570,148,54,'learn_cancel',2,1),
           btn('Reset to Key 37 G2 C0 major',121,414,570,170,54,'learn_reset',2,1)]
    for row in range(4):
        for col in range(4):
            pad_no=(3-row)*4+col+1
            learn.append(value(122+pad_no,61+col*303,264+row*68,250,36,
                               f'Mapped pad A{pad_no:02d}',22,'fff3f5f7'))
    learn += [btn('Learn only A14 CUT MIDI note',140,648,566,170,50,'cutlearn',2,1),
              btn('Cancel separate CUT learn',141,836,566,148,50,'cutcancel',2,1),
              btn('Reset CUT note to Bank A14',142,1001,566,170,50,'cutreset',2,1),
              value(143,53,519,600,30,'Current CUT mapping',17),
              value(144,656,519,546,30,'Last received MIDI note',17)]
    # Real sample waveform: 24 amplitudes (loaded audio, NOT a stock picture),
    # overlayed with an editable horizontal scrub region.
    wave=[*[
      film(f'Wave large {i:02d}',50+i,'wavebar_full.png',91+i*45,178,40,264,24)
      for i in range(24)],
      scrub('SCRATCH THE WAVEFORM',47,71,158,1148,322,'cursor_full.png'),
      value(31,176,502,645,42,'Wave sample filename',20),
      btn('Play wave',36,840,500,100,50,'play',2,1),
      btn('Stop wave',37,950,500,100,50,'stop',2,1),
      slider('Sample position seek',151,234,561,669,36),
      ent('Instant-position wave crossfader','XYPad',{'version':1,'xPositionHandle':'Parameter 7','yPositionHandle':FADER_Y,'image':'crossfader_cap.png'},1065,506,152,55),
    ]
    # Places sidebar, highlighted file list, explicit preview/load, focused cursor.
    browser=[
        btn('Samples root',13,54,159,202,46,'src0',4,0),
        btn('Internal root',13,54,212,202,46,'src1',4,1),
        btn('External storage',13,54,265,202,46,'src2',4,2),
        btn('Recent files',13,54,318,202,46,'src3',4,3),
        btn('Favorite folder',148,54,378,202,46,'import_favorite'),
        btn('Pin current folder',147,54,432,202,46,'import_pin'),
        value(150,311,121,656,28,'Places breadcrumb',20,'ffe7eff7'),
        value(15,1130,121,97,28,'Page number',18,'ffd3dce7'),
        value(16,846,482,396,26,'Browser status',17,'ffe7eff7'),
    ]
    for i in range(6):
        y=168+i*52
        browser.append(film('Selected row '+str(i+1),18+i,'import_selection.png',296,y,952,47,2))
        browser.append(value(18+i,316,y+3,900,38,f'File name {i+1}',22,'fff0f3f8'))
        browser.append(btn(f'Open folder or select audio row {i+1}',90+i,296,y,952,47,'row',2,1))
    browser += [btn('Up directory',24,47,544,93,43,'up'),
        btn('Previous page',26,151,544,93,43,'prev'),btn('Next page',27,251,544,93,43,'next'),
        btn('Audition selected audio',145,357,544,175,43,'import_aud'),
        btn('Stop audition',146,543,544,176,43,'import_stop'),
        btn('Load selected audio into the current slot',28,729,544,223,43,'import_load'),
        knb('Scroll file selection',149,963,542,53,47),
        knb('Load into slot',0,1107,541,59,47),
        value(0,1173,548,57,25,'Slot',16,'ffe7eff7')]
    # Plain controls on a fifth tab deliberately avoid fancy rendering so a
    # Key 37 G2 can distinguish TUI input problems from engine/controller ones.
    panel=Image.new('RGB',(W,H),'#172027');td=ImageDraw.Draw(panel)
    txt(td,(48,34),'TOUCH DIAGNOSTICS  /  MPC KEY 37 GEN 2',27,'#f8d58c',True)
    txt(td,(50,89),'Tap TEST 3 times. Counter should become TAPS: 3. Then PLAY / STOP.',19,'#e8cb96')
    txt(td,(527,170),'BABY ONE-SHOT  /  TAP AGAIN TO RETRIGGER',13,'#e6caaa')
    txt(td,(50,124),'If this page stays dead, try hardware Q-Links. A printed skin alone does not prove touch events.',15,'#b7c1b6')
    txt(td,(795,476),'ANGLE SLIDER TEST',15,'#f4cb72',True)
    rounded(td,(42,154,1234,600),14,'#202b2c','#a57e41',3)
    txt(td,(530,315),'PLATTER DISPLAY CHECK',13,'#e5ebed',True)
    txt(td,(531,342),'IMAGE',10,'#d8dad9',True)
    txt(td,(617,342),'KNOB',10,'#d8dad9',True)
    txt(td,(711,342),'ANGLE',10,'#d8dad9',True)
    panel.save(D/'test_panel.png')
    test=[btn('Test touch press',38,59,202,195,62,'test_tap',2,1),
        btn('PLAY',36,290,202,100,50,'play',2,1),
        btn('STOP',37,405,202,100,50,'stop',2,1),
        btn('TEST BABY one-shot',75,554,203,100,51,'pattern_touch1',2,1),
        value(97,532,269,310,33,'Active test pattern',18),
        value(39,58,311,630,44,'Touch count and motor',27),
        slider('Motor (touch)',2,60,402,320,64),
        slider('Crossfader (touch)',7,414,402,333,64),
        slider('Scratch Speed (touch)',6,790,402,320,64),
        value(31,58,523,660,32,'Loaded sample',22),
        slider('Angle Touch Diagnostic',12,790,514,310,55),
        value(12,1110,524,105,30,'Platter angle value',18),
        knb('Rotary gesture trial',12,884,154,230,230,True),
        btn('Manual TEST CUT toggle',139,58,557,160,43,'testcut',1,1),
        film('Phase monitor Image',46,'spin_strip.png',538,359,46,38,LABEL_FRAMES),
        record_film('Phase monitor Knob','spin_strip.png',(624,359,46,38)),
        value(46,713,359,80,35,'Live record phase',15)]
    # Audio tuning lives behind TEST -> AUDIO, keeping the M7G performance
    # surface uncluttered and preserving all existing controls and indices.
    panel=Image.new('RGB',(W,H),'#171e23');ad=ImageDraw.Draw(panel)
    rounded(ad,(15,15,1265,612),17,'#232c32','#acb7bd',3)
    rounded(ad,(34,29,1246,108),10,'#151d23','#819099',2)
    txt(ad,(55,42),'MPC DJ  /  AUDIO ENGINE',27,'#f0f4f5',True)
    txt(ad,(55,82),'ADVANCED  •  KEEP THESE SETTINGS OUT OF THE LIVE PERFORMANCE DECK',14,'#c1cdd2')
    txt(ad,(77,163),'SC1000 SCRATCH ENGINE',21,'#eff3f5',True)
    txt(ad,(77,199),'SC1000 cubic playback, touch servo and vinyl gain',16,'#bfcbd0')
    txt(ad,(680,163),'CROSSFADER CUT-IN',21,'#eff3f5',True)
    txt(ad,(680,199),'Low values = sharper DJ-style cuts near closed edge',15,'#bfcbd0')
    txt(ad,(77,512),'One scratch engine for platter, motor and Bank A pads.',15,'#bfcbd0')
    txt(ad,(77,549),'Drag the grooves. Grab anywhere without jumping the record.',15,'#bfcbd0')
    panel.save(D/'audio_panel.png')
    audio=[slider('Fader cut in distance',118,697,268,452,115),
           value(118,762,406,344,38,'Current cut in',22)]
    bank=[knb('Choose bank',32,100,248,190,183),
          value(32,176,441,110,35,'Bank choice',21),
          btn('Copy bank files',33,479,210,240,84,'pack',2,1),
          btn('Recall bank files',34,750,210,240,84,'recall',2,1),
          value(35,495,465,650,36,'Bank status',20)]
    def tab(name,i,items,panel,subtab=0):return {'version':1,'tabName':name,'fnKeyIndex':i,'fnKeySubIndex':subtab,
      'componentDefinition':{'version':2,'actions':[],'backgroundData':blank_bg(panel),'ignoreMousePresses':False,'disableCoarseDataWheel':False,'componentsData':items},'qlinkBoundsData':[]}
    pars=json.loads((D.parent/'params.json').read_text())
    reps=[{'key':f'Parameter {i}','value':p['options']} for i,p in enumerate(pars) if 'options' in p]
    tui={'pageData':{'version':1,'componentDefinitions':{'version':2,'importFiles':[],'localComponentDefinitions':[]},
      'replacementStrings':reps,'info':{'version':1,'type':'CompleteDescription'},
      'tabs':[tab('M7G',0,main,'deck_panel.png'),tab('WAVE',1,wave,'wave_panel.png'),tab('PATS',2,expanded,'patterns_panel.png'),tab('CUTS',2,scratch,'cuts_panel.png',1),tab('LEARN',2,learn,'learn_panel.png',2),tab('IMPORT',3,browser,'browser_panel.png'),tab('BANKS',4,bank,'bank_panel.png'),tab('TEST',5,test,'test_panel.png'),tab('AUDIO',5,audio,'audio_panel.png',1)]}}
    (D/'TUI.json').write_text(json.dumps(tui,indent=2)+'\n')
    def qmap(ids):return {f'Q-Link {i+1}':ids[i] if i<len(ids) else -1 for i in range(16)}
    banks=[[48,49,46,47,7,1,2,3,4,11,82,83,84,85,96],[47,151,7,31,36,37,0,46],
           [75,76,77,78,79,80,81,111,112,113,114,115,116,74,11,83],
           [119,120,121,122,123,124,125,126,127,128,129,130,131,132,133,134],
           [0,1,2,3,4,5,6,7,8,9,10],
           [149,13,24,25,26,27,28,145,146,147,148,0,90,91,92,93],
           [32,33,34,35], [38,36,37,39,2,7,6,12,31], [118]]
    q={'version':4,'info':{'version':1,'type':'CompleteDescription'},
       'Screen Mode Q-Links':{'version':4,'map':[{'Tab':([1,2,3,3,3,4,5,6,6][i]),'SubTab':(3 if i==4 else (2 if i in (3,8) else 1)),'Bank Direction':'Row','Q-Links':qmap(x)} for i,x in enumerate(banks)]},
       'Program Mode Q-Links':qmap([7,12,1,0,4,3,2,5,10,6,8,9,13,24,25,28])}
    (D/'Q-Links.json').write_text(json.dumps(q,indent=2)+'\n')
    # Native screenshot is an annotated static preview, not device-verified screenshot.
    im=Image.open(D/'deck_panel.png').convert('RGBA');rec=Image.open(D/'record.png');im.alpha_composite(rec,(28,32));im.alpha_composite(Image.open(D/'arm.png'),(487,76));d=ImageDraw.Draw(im)
    for key,x,y in [('play',42,548),('stop',140,548),('cue',239,548),('set_cue',337,548),('hold_cue',436,548),('rpm33',541,550),('rpm45',605,550)]:
        im.alpha_composite(Image.open(D/(f'{key}_'+('on' if key in ('play','rpm33') else 'off')+'.png')),(x,y))
    d=ImageDraw.Draw(im);txt(d,(809,143),'NO SAMPLE LOADED',17,'#e2c991',True)
    rounded(d,(826,227,1170,249),6,'#161c1e','#bb9349',2)
    rounded(d,(1122,220,1157,260),6,'#d5d4cb','#6e6d69',2)
    txt(d,(810,379),'MANUAL',29,'#d9e3e8',True)
    txt(d,(800,542),'100 BPM',15,'#ffe0a4',True)
    im.convert('RGB').save(D/'preview_m7g.png')
    pv=Image.open(D/'browser_panel.png').convert('RGBA')
    for key,x,y in [('src0',54,159),('src1',54,212),('src2',54,265),('src3',54,318),
                    ('import_favorite',54,378),('import_pin',54,432),('up',47,544),
                    ('prev',151,544),('next',251,544),('import_aud',357,544),
                    ('import_stop',543,544),('import_load',729,544)]:
        pv.alpha_composite(Image.open(D/f'{key}_off.png').convert('RGBA'),(x,y))
    hilite=Image.open(D/'import_selection.png').convert('RGBA').crop((0,47,952,94))
    pv.alpha_composite(hilite,(296,220))
    db=ImageDraw.Draw(pv)
    txt(db,(311,122),'USB/SD / Scratch Crate',20,'#edf2f5',True)
    txt(db,(1129,122),'1/1',18,'#d7e2f1')
    for i,title in enumerate(['/ Drum breaks','Ah–Ow.wav','Vocal Stab.mp3','Turntable Clip.mp4','—','—']):
        txt(db,(316,178+i*52),title,22,'#f3f5f8')
    txt(db,(1180,550),'1',17,'#e3eaf2')
    pv.convert('RGB').save(D/'preview_browser.png')
    bank_prev=Image.open(D/'bank_panel.png').convert('RGBA')
    bank_prev.alpha_composite(Image.open(D/'pack_off.png'),(479,210))
    bank_prev.alpha_composite(Image.open(D/'recall_off.png'),(750,210))
    bdraw=ImageDraw.Draw(bank_prev)
    txt(bdraw,(501,480),'Packed Bank 01 (5 slots)',20,'#f2cd79',True)
    bank_prev.convert('RGB').save(D/'preview_banks.png')
    (D/'README.txt').write_text('Experimental 1280x628 native MPC Gen 2 skin, classic silver SL-1200-style. Main M7G page has NO waveform scrub; WAVE page hosts the editable, sample-derived waveform. Bank A physical pad notes can be learned from the PATS > LEARN subpage. Touch pads and physical MIDI pads play a single scratch per press. Device verification is required.\n')
    print('Created',D,'with',len(main),'deck,',len(scratch),'cuts,',len(browser),'browse controls')
if __name__=='__main__':
    make()
    create_wave_assets()
    from recolor_skin_silver import run as silverize_skin
    silverize_skin()
    for asset in ('spin_strip.png','tape_strip.png'):
        with Image.open(D/asset) as sheet:
            indexed=sheet.quantize(colors=160,method=Image.Quantize.FASTOCTREE)
        indexed.save(D/asset,optimize=True)
    refresh_preview_wave()
