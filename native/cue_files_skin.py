"""One-time migration from D1. The packaged skin is already generated."""
import json,copy
from make_skin_m7g import D,btn,value,blank_bg,Image,ImageDraw,F
r=D.parent
p=json.loads((r/'params.json').read_text())
assert len(p)==331
for k,name,source in [('set','Assign',205),('del','Clear',205),('name','Audio',241)]:
 for i in range(1,9):p.append(dict(p[source],key='link_'+k+str(i),name=f'{name} cue {i}'))
p.append(dict(p[205],key='link_toggle',name='Toggle cue files'))
p.append(dict(p[241],key='link_state',name='Cue mode'))
ui=json.loads((D/'TUI.json').read_text());page=ui['pageData']
q=json.loads((D/'Q-Links.json').read_text());qm=q['Screen Mode Q-Links']['map']
def paint(key,label,w,h,accent='#83e1cf',solid=False):
 for state in ['on','off']:
  lit=state=='on' or solid
  im=Image.new('RGBA',(w,h));d=ImageDraw.Draw(im)
  d.rounded_rectangle((1,1,w-2,h-2),10,fill=accent if lit else '#20303e',outline=accent if lit else '#476072',width=2)
  d.text((w/2,h/2),label,font=F(18,True),anchor='mm',fill='#0c1b22' if lit else '#edf6ff')
  im.save(D/(key+'_'+state+'.png'))
def button(a,pid,label,x,y,w,h,solid=False):
 k='mapbtn'+str(pid);paint(k,label,w,h,solid=solid);a.append(btn(label,pid,x,y,w,h,k,2,1))
idx=next(i for i,t in enumerate(page['tabs']) if t['tabName']=='IMPORT')
t=copy.deepcopy(page['tabs'][idx]);t.update(fnKeySubIndex=1,tabName='CUE FILES')
page['tabs'].insert(idx+1,t)
m=copy.deepcopy(next(x for x in qm if x['Tab']==3 and x['SubTab']==1))
m.update(SubTab=2);m['Q-Links']={k:-1 for k in m['Q-Links']};qm.insert(idx+1,m)
c=t['componentDefinition'];c['backgroundData']=blank_bg('cue_files.png');a=c['componentsData']=[]
im=Image.new('RGB',(1280,628),'#0e1720');d=ImageDraw.Draw(im)
def label(x,y,s,sz=18,col='#c4d4e0'):d.text((x,y),s,font=F(sz,True),fill=col)
label(32,20,'CUE FILES',30,'white')
label(245,30,'Select a file in IMPORT, then tap ASSIGN below.',19)
label(34,87,'SELECTED',16,'#83e1cf')
a.append(value(17,154,73,390,48,'File selection',20))
a.append(value(16,555,73,390,48,'Assignment status',18,'ffffc974'))
a.append(value(356,984,12,260,41,'Current cue mode',19,'ff83e1cf'))
button(a,355,'TOGGLE CUE FILES',975,57,270,64)
for i in range(8):
 x=30+(i//4)*620;y=145+(i%4)*100
 d.rounded_rectangle((x,y,x+598,y+88),12,fill='#192936')
 label(x+14,y+12,f'A{i+1:02}',18,'#83e1cf')
 a.append(value(347+i,x+12,y+37,314,43,'Source '+str(i+1),18))
 button(a,331+i,'ASSIGN',x+326,y+11,134,66,True)
 button(a,339+i,'CLEAR',x+470,y+11,116,66)
label(34,559,'CLEAR restores one original cue. Toggle to hear all original cues without losing files.',19)
label(34,591,'On the deck, position any sample and tap ARM + A01–A08 to save it there. Only that pad changes.',16)
im.save(D/'cue_files.png')
im=Image.open(D/'deck_panel.png');d=ImageDraw.Draw(im);d.rectangle((1038,35,1236,89),fill='#1c2327');d.text((1044,42),'MPC DJ 1.5.0 C2',font=F(18,True),fill='white');im.save(D/'deck_panel.png')
for i,v in enumerate(p[331:],331):
 if 'options' in v:page['replacementStrings'].append(dict(key='Parameter '+str(i),value=v['options']))
for file,obj in [(r/'params.json',p),(D/'Q-Links.json',q),(D/'TUI.json',ui)]:file.write_text(json.dumps(obj,indent=2)+'\n')
(r/'params.lock').write_text(''.join(x['key']+'\n' for x in p))
