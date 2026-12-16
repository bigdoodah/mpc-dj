"""One-time migration of the 1.3.6 skin."""
import json,copy
from make_skin_m7g import D,btn,value,blank_bg,Image,ImageDraw,F
r=D.parent
params=json.loads((r/'params.json').read_text())[:248]
def add(k,name,text=False):
 params.append(dict(params[122 if text else 119],key='map_'+k,name=name))
for k in ['auto','save','cancel']:add(k,k.title()+' map')
for i in range(4):add('view'+str(i),'View '+'ABCD'[i])
for i in range(16):add('fix'+str(i),'Assign pad '+str(i+1))
for i in range(16):add('label'+str(i),'Pad note '+str(i+1),True)
add('status','Pad map status',True)
add('check','Check pads')
(r/'params.json').write_text(json.dumps(params,indent=2)+'\n')
(r/'params.lock').write_text(''.join(p['key']+'\n' for p in params))
ui=json.loads((D/'TUI.json').read_text());page=ui['pageData']
q=json.loads((D/'Q-Links.json').read_text());qm=q['Screen Mode Q-Links']['map']
tabs={t['tabName']:t for t in page['tabs']}
if 'PAD MAP' in tabs:quit()
links={(x['Tab']-1,x['SubTab']-1):x for x in qm}
new=[];maps=[]
def place(name,i,j,newname=None):
 t=tabs[name];m=copy.deepcopy(links[t['fnKeyIndex'],t['fnKeySubIndex']])
 t.update(fnKeyIndex=i,fnKeySubIndex=j,tabName=newname or name)
 m.update(Tab=i+1,SubTab=j+1)
 if name=='PAD MAP':m['Q-Links']={k:-1 for k in m['Q-Links']}
 new.append(t);maps.append(m)
def items(k):return tabs[k]['componentDefinition']['componentsData']
def paint(key,label,w,h,accent='#83e1cf',solid=False):
 for state in ['on','off']:
  lit=state=='on' or solid
  im=Image.new('RGBA',(w,h));d=ImageDraw.Draw(im)
  d.rounded_rectangle((1,1,w-2,h-2),10,fill=accent if lit else '#20303e',outline=accent if lit else '#476072',width=2)
  d.text((w/2,h/2),label,font=F(18,True),anchor='mm',fill='#0c1b22' if lit else '#edf6ff')
  im.save(D/(key+'_'+state+'.png'))
def button(a,pid,label,x,y,w,h,solid=False):
 k='mapbtn'+str(pid);paint(k,label,w,h,solid=solid);a.append(btn(label,pid,x,y,w,h,k,2,1))
tabs['PAD MAP']=copy.deepcopy(tabs['LEARN'])
c=tabs['PAD MAP']['componentDefinition'];c['backgroundData']=blank_bg('pad_map.png');a=c['componentsData']=[]
im=Image.new('RGB',(1280,628),'#0e1720');d=ImageDraw.Draw(im)
def title(x,y,s,size=18,col='#c1d2df'):d.text((x,y),s,font=F(size,True),fill=col)
title(36,22,'PAD MAP',30,'white');title(230,30,'Choose a bank, then tap EDIT and hit a physical pad.',18)
for j in range(4):button(a,251+j,'BANK '+'ABCD'[j],36+202*j,91,190,62)
for i in range(16):
 x=36+202*(i%4);y=167+(3-i//4)*96
 d.rounded_rectangle((x,y,x+190,y+84),10,fill='#162632')
 a.append(value(271+i,x+10,y+11,108,60,'Note '+str(i+1),19,'ff9eeadc'))
 button(a,255+i,'EDIT',x+110,y+8,73,68)
title(877,96,'CHROMATIC  /  CONTINUOUS',18,'#83e1cf')
title(877,133,'Select Auto Map, then hit A01.',17)
for j,(pid,l) in enumerate([(248,'AUTO MAP A–D'),(288,'CHECK PADS'),(249,'SAVE DEFAULT'),(250,'CANCEL / EXIT CHECK')]):
 button(a,pid,l,876,177+92*j,364,74,j==0)
a.append(value(287,862,14,396,58,'Map status',24,'ffffc974'))
a.append(value(144,38,554,460,50,'MIDI input',21))
title(513,570,'Check Pads listens without playing. Tap Cancel to resume.',17)
im.save(D/'pad_map.png')
for l in 'BCD':
 k='BANK '+l;v=items(k)
 # Keep manual mapping available in a separate panel.
 v[:]=v[:17]
 button(v,74,'STOP CUTS',38,541,224,62)
 v.append(value(dict(B=203,C=241,D=246)[l],905,543,346,56,'Pad status',19))
 im=Image.open(D/('scratch_'+l.lower()+'.png'));d=ImageDraw.Draw(im)
 d.rectangle((0,0,1279,101),fill='#10171e')
 title(38,16,'BANK '+l+'    /    '+dict(B='SCRATCH PRESETS',C='CUTS & COMBOS',D='TURNTABLIST')[l],28,'white')
 title(38,65,'Select a cue in Bank A. Tap any scratch to play or restart it.',18,'#91dfd1')
 title(948,21,'PLAYING',15)
 title(303,562,'Scratch Capture   /   MIDI channel 16',17)
 im.save(D/('scratch_'+l.lower()+'.png'))
# Optional calibration for non-chromatic banks.
tabs['MANUAL']=copy.deepcopy(tabs['LEARN'])
c=tabs['MANUAL']['componentDefinition'];c['backgroundData']=blank_bg('manual_map.png');a=c['componentsData']=[]
im=Image.new('RGB',(1280,628),'#0e1720');d=ImageDraw.Draw(im)
title(36,26,'MANUAL LEARN',28,'white');title(36,81,'Use for a custom layout. Select the physical bank and press pads 01 through 16 in order.')
for j,(l,pid,stat) in enumerate([('A',119,122),('B',200,203),('C',237,241),('D',242,246)]):
 y=143+j*100
 button(a,pid,'LEARN '+l,36,y,206,72);button(a,pid+1,'CANCEL',253,y,163,72)
 button(a,pid+2,'RESET '+l if j<2 else 'MIDI OFF',426,y,180,72)
 a.append(value(stat,650,y,590,72,'Status '+l,22))
a.append(value(144,36,543,485,50,'Last MIDI',20))
title(528,556,'Extra CUT note')
button(a,140,"LEARN",740,539,154,62);button(a,141,"CANCEL",906,539,154,62);button(a,142,"RESET CUT",1072,539,165,62)
im.save(D/'manual_map.png')
# Merge the single audio adjustment into the unused bottom-right control slot.
v=items('CUTS');v.pop(0);u=items('AUDIO')
u[0]['bounds']['bounds']='949 435 240 90';u[1]['bounds']['bounds']='978 530 200 42';v.extend(u)
im=Image.open(D/'cuts_panel.png');d=ImageDraw.Draw(im);d.rectangle((932,392,1218,615),fill='#1d2529');title(957,403,'FADER CUT-IN',17);im.save(D/'cuts_panel.png')
place('M7G',0,0);place('CUTS',0,1,'CONTROLS')
place('PATS',1,0,'BANK A')
for j,l in enumerate('BCD'):place('BANK '+l,1,j+1)
place('IMPORT',2,0);place('BANKS',3,0);place('TAKES',3,1)
place('PAD MAP',4,0);place('MANUAL',4,1);place('DJ MIDI',4,2)
for m in maps:
 if m['Tab']==5 and m['SubTab']==2:m['Q-Links']={k:-1 for k in m['Q-Links']}
 if m['Tab']==1 and m['SubTab']==2:m['Q-Links']={f'Q-Link {i+1}':v for i,v in enumerate([0,1,2,3,4,5,6,7,8,9,10,118,-1,-1,-1,-1])}
 if m['Tab']==2 and m['SubTab']==1:m['Q-Links']={f'Q-Link {i+1}':v for i,v in enumerate([85,86,87,88,182,183,184,185,75,76,77,78,139,80,81,111])}
im=Image.open(D/'patterns_panel.png');d=ImageDraw.Draw(im)
d.rectangle((665,545,1260,608),fill='#141b20');title(740,555,'PAD MAP    /    AUTO MAP A–D',17);im.save(D/'patterns_panel.png')
im=Image.open(D/'deck_panel.png');d=ImageDraw.Draw(im)
d.rectangle((1038,35,1236,89),fill='#1c2327');title(1062,42,'MPC DJ 1.3.9',18);im.save(D/'deck_panel.png')
page['tabs']=new;q['Screen Mode Q-Links']['map']=maps
for j,p in enumerate(params[248:],248):
 if 'options' in p:page['replacementStrings'].append(dict(key='Parameter '+str(j),value=p['options']))
for k,o in [('Q-Links',q),('TUI',ui)]: (D/(k+'.json')).write_text(json.dumps(o,indent=2)+'\n')
