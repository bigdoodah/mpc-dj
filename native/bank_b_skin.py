"""Apply to the production nine-tab 1.2 skin after dj_ui and eight_cue_skin."""
from make_skin_m7g import D,Image,ImageDraw,txt,rounded,smallbtn,btn,holdbtn,value,blank_bg
import json
native=D.parent
names=['Flare','Reverse Stab','2Click Flare','Orbit','Boomerang','Scribble','3Click Flare','Double Chirp','Chirp Flare','Delayed Flare','Double Tear','Crab Orbit','Triplet Chop','Autobahn Mix','Chirp Orbit','Stab Tear Flare']
p=json.loads((native/'params.json').read_text())[:190]
assert p[-1]['key']=='hot_midi8'
for i in range(14,24):p.append(dict(p[111],key=f'pattern_tap{i}',name=names[i-8]))
for k in ['start','cancel','reset']:p.append(dict(p[111],key='bank_b_'+k,name='Bank B '+k))
for k in ['bank_b_status','active_gesture']:p.append(dict(p[122],key=k,name=k.replace('_',' ').title()))
(native/'params.json').write_text(json.dumps(p,indent=2)+'\n')
(native/'params.lock').write_text(''.join(x['key']+'\n' for x in p))
def pad(key,number,label,desc,accent):
 for on in (False,True):
  im=Image.new('RGBA',(283,81));d=ImageDraw.Draw(im)
  rounded(d,(2,2,280,78),10,accent if on else '#202d35',accent,2)
  fg='#101820' if on else accent
  txt(d,(16,11),number,14,fg,True)
  txt(d,(70,12),desc,11,fg,True)
  txt(d,(16,34),label,22,'#101820' if on else '#fafbff',True)
  im.save(D/(key+('_on.png' if on else '_off.png')))
o=json.loads((D/'TUI.json').read_text())
data=o['pageData']
tabs=data['tabs']
tabs[:]=[t for t in tabs if t['tabName']!='BANK B']
for t in tabs:
 items=t['componentDefinition']['componentsData']
 if t['tabName']=='PATS':
  pad('bankpad13','A13','CUT','HOLD TO MUTE','#ff7b74')
  items[0]=holdbtn('A13 CUT',139,36,133,283,81,'bankpad13')
 for c in items:
  if c['componentData']['name'] in ('Active scratch technique','Current technique'):c['componentData']['data']['handleName']='Parameter 204'
for file,box,at,label in [('deck_panel.png',(792,232,1051,261),(799,239),'8 CUES  /  A13 CUT  /  BANK B'),('patterns_panel.png',(42,70,1210,92),(50,74),'A01–08 HOT CUES     /     A13 HOLD TO CUT     /     BANK B FOR 16 SCRATCHES')]:
 im=Image.open(D/file).convert('RGB');d=ImageDraw.Draw(im);d.rectangle(box,fill=im.getpixel(box[:2]));txt(d,at,label,12,'#cde0e9',True);im.save(D/file)
im=Image.new('RGB',(1280,628),'#111a20');d=ImageDraw.Draw(im)
txt(d,(38,27),'BANK B    /    SCRATCH PRESETS',28,'#f5f8fa',True)
txt(d,(39,77),'SELECT A CUE IN BANK A     /     TAP TO PLAY ONCE     /     TAP AGAIN TO RESTART',15,'#abc0cb',True)
txt(d,(947,33),'PLAYING',13,'#69dfc9',True)
d.line((36,108,1231,108),fill='#435765',width=2)
im.save(D/'scratch_b.png')
items=[value(204,948,55,278,36,'Playing',22)]
ids=[79,112,113,114,115,116]+list(range(190,200))
for j,label in enumerate(names):
 row=j//4;key=f'scratch_b{j+1:02d}'
 pad(key,f'B{j+1:02d}',label,'2 BEATS' if j>=13 else '1 BEAT',['#60d9ca','#89bdf5','#c2a7fa','#ffc26b'][row])
 items.append(btn(label,ids[j],36+304*(j%4),428-100*row,283,81,key,2,1))
for i,(k,label) in enumerate([('learn','LEARN B'),('cancel','CANCEL'),('reset','RESET B')]):
 key='b_'+k;smallbtn(key,label,146,54);items.append(btn(label,200+i,36+i*158,542,146,54,key,2,1))
items.append(value(203,530,548,690,42,'Bank B status',22))
tabs.insert(4,dict(version=1,tabName='BANK B',fnKeyIndex=1,fnKeySubIndex=3,componentDefinition=dict(version=2,actions=[],backgroundData=blank_bg('scratch_b.png'),ignoreMousePresses=False,disableCoarseDataWheel=False,componentsData=items),qlinkBoundsData=[]))
data['replacementStrings']=[s for s in data['replacementStrings'] if int(s['key'].split()[-1])<190]+[dict(key=f'Parameter {i}',value=p[i]['options']) for i in range(190,203)]
(D/'TUI.json').write_text(json.dumps(o,indent=2)+'\n')
q=json.loads((D/'Q-Links.json').read_text());m=q['Screen Mode Q-Links']['map']
m[:]=[x for x in m if (x['Tab'],x['SubTab'])!=(2,4)]
m.insert(4,{'Tab':2,'SubTab':4,'Bank Direction':'Row','Q-Links':{f'Q-Link {i+1}':n for i,n in enumerate(ids)}})
(D/'Q-Links.json').write_text(json.dumps(q,indent=2)+'\n')
