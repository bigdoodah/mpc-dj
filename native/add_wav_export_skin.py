"""Append the WAV export controls to the already branded MPC DJ skin."""
from PIL import Image, ImageDraw
from make_skin_m7g import D, btn, value, smallbtn, txt, rounded
import json
p=D/'TUI.json'
tui=json.loads(p.read_text())
page=tui['pageData']
takes=next(x for x in page['tabs'] if x['tabName']=='TAKES')
items=takes['componentDefinition']['componentsData']
if any('Parameter 169' in json.dumps(item) for item in items):
    raise SystemExit('WAV controls already installed')
smallbtn('take_export','EXPORT WAV',200,70)
items.extend([btn('',169,467,447,200,70,'take_export',2,1),
              value(170,688,462,521,39,'WAV Export Status',20)])
page['replacementStrings'].append({'key':'Parameter 169','value':['Off','On']})
p.write_text(json.dumps(tui,indent=2)+'\n')
p=D/'Q-Links.json'; links=json.loads(p.read_text())
take_links=next(x for x in links['Screen Mode Q-Links']['map'] if (x['Tab'],x['SubTab'])==(takes['fnKeyIndex']+1,takes['fnKeySubIndex']+1))
take_links['Q-Links']['Q-Link 6']=169
p.write_text(json.dumps(links,indent=2)+'\n')
image=Image.open(D/'takes_panel.png').convert('RGB')
g=ImageDraw.Draw(image)
rounded(g,(683,446,1209,517),9,'#121c21','#594a35',2)
txt(g,(698,453),'EXPORT STATUS',11,'#d8b06d',True)
image.save(D/'takes_panel.png')
for name in ('deck_panel.png','preview_m7g.png'):
    image=Image.open(D/name).convert('RGB')
    g=ImageDraw.Draw(image)
    g.rectangle((1068,42,1239,63), fill='#20262a')
    txt(g,(1070,44),'WAV 0.6.5',15,'#f2c55b',True)
    image.save(D/name)
