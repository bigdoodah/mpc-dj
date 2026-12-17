"""Migrate the 1.3.9 assets once before packaging."""
import re,json,copy
from make_skin_m7g import D,btn,value,blank_bg,Image,ImageDraw,F
r=D.parent
p=json.loads((r/'params.json').read_text())
assert len(p)==289
scores=re.findall(r'SCORE\("([^"]+)",\d+,([^\n]+)\)',(r/'sc1000/battle.h').read_text())
assert len(scores)==32
for i in range(162,171):p[i]=dict(key='reserved_'+str(i),name='Reserved',min=0,max=1,default=0,automatable=False)
for i,(name,_) in enumerate(scores):p.append(dict(p[205],key='pattern_tap'+str(56+i),name=name))
for i,l in enumerate('EF'):p.append(dict(p[251],key='map_view'+str(4+i),name='View '+l))
for l in 'EF':
 for i in (237,238,239,241):p.append(dict(p[i],key=p[i]['key'].replace('bank_c','bank_'+l.lower()),name=p[i]['name'].replace('C ',l+' ').replace('LEARN C','LEARN '+l)))
ui=json.loads((D/'TUI.json').read_text());page=ui['pageData']
q=json.loads((D/'Q-Links.json').read_text());qm=q['Screen Mode Q-Links']['map']
qm[:]=[m for m in qm if (m['Tab'],m['SubTab'])!=(4,2)]
page['tabs'][:]=[t for t in page['tabs'] if t['tabName']!='TAKES']
tabs={t['tabName']:t for t in page['tabs']}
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
a=items('M7G');a[:]=[x for x in a if not x['componentData']['name'].startswith('take_')]
a.append(value(204,798,408,430,38,'Active routine',21,'ff83e1cf'))
im=Image.open(D/'deck_panel.png');d=ImageDraw.Draw(im);d.rectangle((790,407,1236,451),fill='#1c2327');d.rectangle((1038,35,1236,89),fill='#1c2327');d.text((1044,42),'MPC DJ 1.4.2 D1',font=F(18,True),fill='white');im.save(D/'deck_panel.png')
a=items('PAD MAP');del a[:4]
for j,pid in enumerate([251,252,253,254,321,322]):button(a,pid,'BANK '+'ABCDEF'[j],36+134*j,91,125,62)
paint('mapbtn248','AUTO MAP A–F',364,74,solid=True)
for j,l in enumerate('EF'):
 t=copy.deepcopy(tabs['BANK D']);t.update(fnKeyIndex=5,fnKeySubIndex=j,tabName='BANK '+l)
 page['tabs'].append(t)
 m=copy.deepcopy(qm[-1]);m.update(Tab=6,SubTab=j+1);m['Q-Links']={k:-1 for k in m['Q-Links']};qm.append(m)
 c=t['componentDefinition'];file='battle_'+l+'.png';c['backgroundData']=blank_bg(file);a=c['componentsData']=[]
 im=Image.new('RGB',(1280,628),'#0e1720');d=ImageDraw.Draw(im)
 accent=['#83e1cf','#ffbd75'][j]
 d.text((32,23),['E   /   A-TRAK INSPIRED','F   /   DJ QBERT INSPIRED'][j],font=F(32,True),fill=accent)
 d.text((34,76),'Tap a pad to start from the active cue. Tap another to switch.',font=F(19,True),fill='#cedee7')
 a.append(value(204,820,30,420,60,'Active routine',24,'ff'+accent[1:]))
 for i in range(16):
  name,seq=scores[j*16+i];bars=len(''.join(re.findall(r'"([^"]*)"',seq)))//4
  k='score'+l+str(i)
  for state in ['on','off']:
   pic=Image.new('RGBA',(294,90));b=ImageDraw.Draw(pic);lit=state=='on'
   b.rounded_rectangle((1,1,292,88),12,fill=accent if lit else '#20303e',outline=accent if lit else '#476072',width=2)
   b.text((15,11),f'{l}{i+1:02}     /     {bars} BAR'+('S' if bars>1 else ''),font=F(16,True),fill='#172631' if lit else accent)
   size=22
   while b.textlength(name,font=F(size,True))>266:size-=1
   b.text((15,41),name,font=F(size,True),fill='#152533' if lit else 'white')
   pic.save(D/(k+'_'+state+'.png'))
  a.append(btn(name,289+j*16+i,31+304*(i%4),429-100*(i//4),294,90,k,2,1))
 for z,label in enumerate(['LEARN '+l,'CANCEL','MIDI OFF']):button(a,323+4*j+z,label,31+171*z,543,160,64)
 a.append(value(326+4*j,552,543,380,64,'Bank status',20))
 button(a,74,'STOP CUTS',943,543,294,64,True)
 im.save(D/file)
page['replacementStrings']=[x for x in page['replacementStrings'] if x['key'] not in ['Parameter '+str(i) for i in range(162,171)]]
for i,v in enumerate(p[289:],289):
 if 'options' in v:page['replacementStrings'].append(dict(key='Parameter '+str(i),value=v['options']))
for file,obj in [(r/'params.json',p),(D/'Q-Links.json',q),(D/'TUI.json',ui)]:file.write_text(json.dumps(obj,indent=2)+'\n')
(r/'params.lock').write_text(''.join(x['key']+'\n' for x in p))
