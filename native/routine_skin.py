"""Add C and D to the v1.2.1 performance skin. Preserve old parameter indices."""
from make_skin_m7g import D,Image,ImageDraw,txt,rounded,smallbtn,btn,value,blank_bg
import json
native=D.parent
names=json.loads((native/'routine_names.json').read_text())
p=json.loads((native/'params.json').read_text())[:205]
assert p[-1]['key']=='active_gesture'
for j,name in enumerate(names):p.append(dict(p[111],key=f'pattern_tap{24+j}',name=name))
o=json.loads((D/'TUI.json').read_text());data=o['pageData'];tabs=data['tabs']
q=json.loads((D/'Q-Links.json').read_text());m=q['Screen Mode Q-Links']['map']
tabs[:]=[t for t in tabs if t['tabName'] not in ('BANK C','BANK D')]
m[:]=[x for x in m if (x['Tab'],x['SubTab']) not in ((1,2),(1,3))]
for b,letter in enumerate('CD'):
 low=letter.lower();accent=['#6cdfc3','#ffbb66'][b]
 panel='scratch_'+low+'.png'
 im=Image.new('RGB',(1280,628),'#10171e');d=ImageDraw.Draw(im)
 txt(d,(38,25),['BANK C    /    CUTS & COMBOS','BANK D    /    TURNTABLIST'][b],28,'#f5f8fa',True)
 txt(d,(39,75),'ONE SHOT    /    SELECT CUE IN A    /    TAP TO RESTART    /    LEARN '+letter+'01–'+letter+'16',15,accent,True)
 txt(d,(931,23),'PLAYING     /     MPC DJ 1.3.0',13,accent,True)
 d.line((36,106,1231,106),fill='#435765',width=2);im.save(D/panel)
 items=[value(204,931,48,309,39,'Playing',23)]
 ids=[]
 for j in range(16):
  idx=16*b+j;pid=205+idx;ids.append(pid)
  key='scratch_'+low+str(j+1).zfill(2);label=names[idx]
  beats=(1 if j<8 else 2) if b==0 else (4 if j<12 else 8)
  for on in (False,True):
   im=Image.new('RGBA',(283,81));d=ImageDraw.Draw(im)
   rounded(d,(2,2,280,78),10,accent if on else '#1c2934',accent,2)
   fg='#101820' if on else accent
   txt(d,(14,10),f'{letter}{j+1:02d}      {beats} BEAT'+('S' if beats>1 else ''),13,fg,True)
   txt(d,(14,34),label,20,'#101820' if on else '#fafbff',True)
   im.save(D/(key+('_on.png' if on else '_off.png')))
  items.append(btn(label,pid,36+304*(j%4),428-100*(j//4),283,81,key,2,1))
 for i,(k,label) in enumerate([('start','LEARN '+letter),('cancel','CANCEL'),('off','MIDI OFF'),('preset',['C MAJOR','108–123'][b]),('stop','STOP CUTS')]):
  key=low+'_'+k;smallbtn(key,label,146,54)
  pid=74 if i==4 else len(p)
  if i<4:p.append(dict(p[111],key='bank_'+low+'_'+k,name=letter+' '+label))
  items.append(btn(label,pid,36+i*154,542,146,54,key,2,1))
 items.append(value(len(p),830,527,406,40,'Pad status',20))
 items.append(value(144,830,568,406,36,'Last MIDI',17,('ff'+accent[1:])))
 p.append(dict(p[122],key='bank_'+low+'_status',name=letter+' MIDI Status'))
 tabs.insert(1+b,dict(version=1,tabName='BANK '+letter,fnKeyIndex=0,fnKeySubIndex=b+1,componentDefinition=dict(version=2,actions=[],backgroundData=blank_bg(panel),ignoreMousePresses=False,disableCoarseDataWheel=False,componentsData=items),qlinkBoundsData=[]))
 m.insert(1+b,{'Tab':1,'SubTab':2+b,'Bank Direction':'Row','Q-Links':{f'Q-Link {i+1}':n for i,n in enumerate(ids)}})
data['replacementStrings']=[s for s in data['replacementStrings'] if int(s['key'].split()[-1])<205]+[dict(key=f'Parameter {i}',value=p[i]['options']) for i in range(205,len(p)) if 'options' in p[i]]
for f,x in [(D/'TUI.json',o),(D/'Q-Links.json',q),(native/'params.json',p)]:f.write_text(json.dumps(x,indent=2)+'\n')
(native/'params.lock').write_text(''.join(x['key']+'\n' for x in p))
