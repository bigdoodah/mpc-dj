"""Add take controls without regenerating the base MPC deck artwork."""
from PIL import Image, ImageDraw
from make_skin_m7g import D, btn, value, blank_bg, smallbtn, txt, rounded
import json
p=D/'TUI.json'
tui=json.loads(p.read_text());data=tui['pageData']
tabs=data['tabs']
m7g=tabs[0]['componentDefinition']['componentsData']
m7g[:]=[x for x in m7g if x['componentData']['name'] not in
        ('Active scratch technique','take_arm','take_end','take_status_main')]
for key,label,w,h in [('take_arm','TAKE REC',104,38),('take_end','END',86,38),
                       ('take_preview','PREVIEW',166,70),('take_learn','LEARN PAD',192,70)]:
    smallbtn(key,label,w,h)
for i in range(4):smallbtn('takeslot'+str(i+1),'TAKE '+str(i+1),245,82)
m7g.extend([
    btn('TAKE REC',162,798,408,104,38,'take_arm',2,1),
    btn('END',163,913,408,86,38,'take_end',2,1),
    value(167,1010,412,220,31,'take_status_main',14),
    value(97,1056,380,172,26,'Active scratch technique',12)])
tray=Image.new('RGB',(1280,628),'#152128');g=ImageDraw.Draw(tray)
rounded(g,(27,19,1253,609),16,'#1c282f','#6d5a40',2)
txt(g,(62,44),'SCRATCH TAKES',34,'#f8ce80',True)
txt(g,(63,101),'Choose a slot, then use TAKE REC on M7G. The first platter grab starts recording.',18,'#dce1e3')
txt(g,(63,134),'Hit END to save. PREVIEW auditions it. LEARN PAD lets one MPC note replay the whole take.',18,'#dce1e3')
rounded(g,(62,320,1209,418),10,'#121c21','#594a35',2)
txt(g,(79,337),'SELECTED TAKE',14,'#d8b06d',True)
txt(g,(62,541),'12 seconds per slot  /  Project save retains your moves; keep the original source sample.',16,'#acbbc2')
tray.save(D/'takes_panel.png')
items=[btn('',164,65+i*285,196,245,82,'takeslot'+str(i+1),4,i) for i in range(4)]
items += [value(167,79,362,460,39,'Take Status',23),
          value(168,576,362,618,39,'Take Info',23),
          btn('',165,63,447,166,70,'take_preview',2,1),
          btn('',166,251,447,192,70,'take_learn',2,1)]
tabs[:]=[x for x in tabs if x['tabName']!='TAKES']
tabs.insert(7,{'version':1,'tabName':'TAKES','fnKeyIndex':4,'fnKeySubIndex':1,
    'componentDefinition':{'version':2,'actions':[],'backgroundData':blank_bg('takes_panel.png'),
     'ignoreMousePresses':False,'disableCoarseDataWheel':False,'componentsData':items},'qlinkBoundsData':[]})
data['replacementStrings']=[x for x in data['replacementStrings'] if x['key'] not in ('Parameter 162','Parameter 163','Parameter 164','Parameter 165','Parameter 166')]+[
    {'key':'Parameter '+str(i),'value':['1','2','3','4'] if i==164 else ['Off','On']} for i in range(162,167)]
p.write_text(json.dumps(tui,indent=2)+'\n')
p=D/'Q-Links.json';q=json.loads(p.read_text());items=q['Screen Mode Q-Links']['map']
items[:]=[x for x in items if (x['Tab'],x['SubTab'])!=(5,2)]
items.insert(7,{'Tab':5,'SubTab':2,'Bank Direction':'Row',
    'Q-Links':{f'Q-Link {i+1}':[164,162,163,165,166][i] if i<5 else -1 for i in range(16)}})
p.write_text(json.dumps(q,indent=2)+'\n')
deck=Image.open(D/'deck_panel.png').convert('RGB')
dr=ImageDraw.Draw(deck)
dr.rectangle((1068,42,1239,63),fill='#20262a')
txt(dr,(1070,44),'TAKES 0.6.2',15,'#f2c55b',True)
dr.rectangle((790,380,1229,405),fill='#11191c')
txt(dr,(795,384),'SCRATCH TAKE  /  BANKS > TAKES',13,'#dde4e8',True)
deck.save(D/'deck_panel.png')
preview=Image.open(D/'preview_m7g.png').convert('RGB')
for region in [(1068,42,1240,64),(790,380,1230,406)]:
    preview.paste(deck.crop(region),region)
for key,x,_ in [('take_arm',798,104),('take_end',913,86)]:
    im=Image.open(D/(key+'_off.png'));preview.paste(im,(x,408),im)
preview.save(D/'preview_m7g.png')
