"""Remove diagnostics and the duplicate waveform control surface from the MPC UI."""
import json
from PIL import Image, ImageDraw
from make_skin_m7g import D, txt

removed={'WAVE','TEST'}
tui_file=D/'TUI.json'
ql_file=D/'Q-Links.json'
tui=json.loads(tui_file.read_text())
links=json.loads(ql_file.read_text())
old=[]
for tab in tui['pageData']['tabs']:
    if tab['tabName'] not in removed:
        old.append(((tab['fnKeyIndex']+1,tab['fnKeySubIndex']+1),tab))
roots=sorted({key[0] for key,_ in old})
table={i:j for j,i in enumerate(roots)}
by_key={(row['Tab'],row['SubTab']):row for row in links['Screen Mode Q-Links']['map']}
rows=[]
for key,tab in old:
    tab['fnKeyIndex']=table[key[0]]
    if tab['tabName']=='AUDIO': tab['fnKeySubIndex']=0
    row=by_key[key]
    row.update(Tab=tab['fnKeyIndex']+1,SubTab=tab['fnKeySubIndex']+1)
    rows.append(row)
links['Screen Mode Q-Links']['map']=rows
for mapping in [r['Q-Links'] for r in rows]+[links['Program Mode Q-Links']]:
    for k,v in mapping.items():
        if v in (38,39,47,151): mapping[k]=-1
tui['pageData']['tabs']=[t for _,t in old]
tui_file.write_text(json.dumps(tui,indent=2)+'\n')
ql_file.write_text(json.dumps(links,indent=2)+'\n')

for file in ('deck_panel.png','preview_m7g.png'):
    im=Image.open(D/file).convert('RGB')
    draw=ImageDraw.Draw(im)
    draw.rectangle((1068,42,1239,63),fill='#20262a')
    txt(draw,(1070,44),'MIDI 0.6.4',15,'#f2c55b',True)
    im.save(D/file)
