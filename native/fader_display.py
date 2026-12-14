"""Add an output-only cap behind the manual XY surface on M7G."""
from pathlib import Path
from PIL import Image,ImageDraw
import copy,json
root=Path(__file__).parent
skin=root/'skin_m7g'
path=root/'params.json'
params=json.loads(path.read_text())
if len(params)==247:
    params.append(dict(params[46],key='fader_display',name='Fader Display',default=1))
assert len(params)==248 and params[247]['key']=='fader_display'
path.write_text(json.dumps(params,indent=2)+'\n')
(root/'params.lock').write_text(''.join(p['key']+'\n' for p in params))
t=skin/'TUI.json'
j=json.loads(t.read_text())
items=j['pageData']['tabs'][0]['componentDefinition']['componentsData']
items[:]=[c for c in items if c['componentData']['name']!='Live fader display']
touch=next(c for c in items if c['componentData']['name']=='Instant-position touch crossfader')
_,_,w,h=map(int,touch['bounds']['bounds'].split())
strip=Image.new('RGBA',(w,h*101))
for k in range(101):
    x=round((w-40)*k/100)
    y=k*h+(h-52)//2
    d=ImageDraw.Draw(strip)
    d.rounded_rectangle((x+2,y+2,x+37,y+49),5,fill='#19252b',outline='#81939d')
    d.rounded_rectangle((x+5,y+5,x+34,y+46),3,fill='#d9e1e5')
    for dx in (10,14,25,29):
        d.line((x+dx,y+12,x+dx,y+39),fill='#84949e',width=2)
    d.rectangle((x+18,y+5,x+21,y+46),fill='#13252d')
    d.rectangle((x+19,y+6,x+20,y+45),fill='#54ffe1')
strip.save(skin/'fader_motion.png',optimize=True)
Image.new('RGBA',(40,52)).save(skin/'fader_touch.png')
touch['componentData']['data']['image']='fader_touch.png'
display=copy.deepcopy(items[2])
assert display['componentData']['type']=='Image'
display['bounds']['bounds']=touch['bounds']['bounds']
display['componentData']['name']='Live fader display'
display['componentData']['data'].update(image='fader_motion.png',numFrames=101,handleName='Parameter 247')
items.insert(items.index(touch),display)
t.write_text(json.dumps(j,indent=2)+'\n')
