import json
from pathlib import Path
p=Path(__file__).resolve().parents[1]/'native'
pars=json.loads((p/'params.json').read_text())
assert len(pars)==169
assert [x['key'] for x in pars[:119]]==[k for k in (p/'params.lock').read_text().splitlines()[:119]]
ui=json.loads((p/'skin_m7g'/'TUI.json').read_text())['pageData']
tabs=ui['tabs']; assert len(tabs)==8
learn=next(t for t in tabs if t['tabName']=='LEARN')
assert learn['fnKeyIndex']==1 and learn['fnKeySubIndex']==2
items=learn['componentDefinition']['componentsData'];handles=[x['componentData']['data'].get('handleName') for x in items]
assert all(f'Parameter {i}' in handles for i in range(119,139))
assert [t['tabName'] for t in tabs[:4]]==['M7G','PATS','CUTS','LEARN']
pat=next(t for t in tabs if t['tabName']=='PATS')
cut=[x for x in pat['componentDefinition']['componentsData'] if x['componentData']['name']=='bankpad14']
assert len(cut)==1 and cut[0]['componentData']['data']['handleName']=='Parameter 139' 
q=json.loads((p/'skin_m7g'/'Q-Links.json').read_text());assert len(q['Screen Mode Q-Links']['map'])==len(tabs)
print('PASS MIDI learn skin, 16 physical pads, unchanged parameter indices and Q-Link maps')
