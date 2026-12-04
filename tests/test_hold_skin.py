import json
from pathlib import Path
p=Path(__file__).resolve().parents[1]/"native"
ui=json.loads((p/"skin_m7g/TUI.json").read_text())
params=json.loads((p/"params.json").read_text())
assert len(params)==169
assert len(ui["pageData"]["tabs"])==8
pats=ui['pageData']['tabs'][1]
assert pats['fnKeyIndex']==1 and pats['fnKeySubIndex']==0 and pats['tabName']=='PATS'
buttons=[v['componentData'] for v in pats['componentDefinition']['componentsData'] if v['componentData']['name'].startswith('bankpad') or v['componentData']['name'].startswith('Bank A pad')]
assert len(buttons)==16
nums=[13,14,15,16,9,10,11,12,5,6,7,8,1,2,3,4]
for n,button in zip(nums,buttons):
 if n<=13:
  assert button['data']['handleName']==f"Parameter {(74+n) if n<=7 else (111+n-8)}"
  assert button['data']['gestureBehaviour']=='Instant'
 elif n==14: assert button['data']['handleName']=='Parameter 139'
 elif n==15: assert button['data']['handleName']=='Parameter 11'
 else: assert button['data']['handleName']=='ResetOnGestureEnd/Parameter 83'
print("PASS: all 13 scratch widgets are Instant, CUT and HOLD CUE mappings unchanged")
