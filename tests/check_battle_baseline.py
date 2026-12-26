#!/usr/bin/env python3
"""Guard the protected 2.0.1 Build 2012 baseline. New parameters append only."""
import hashlib,json,sys
from pathlib import Path
root=Path(__file__).resolve().parents[1]
p=json.loads((root/'native/params.json').read_text())
assert len(p)>=3403
prefix=json.dumps(p[:3403],sort_keys=True,separators=(',',':'),ensure_ascii=False)
assert hashlib.sha256(prefix.encode()).hexdigest()=="87b08ae718b10dadbc37f01b015d1aca7a82ff4f051c03f144b09c27a27dffec", "Protected parameter descriptors changed"
assert [x['key'] for x in p[3401:3403]]==['wave_touch_x','wave_touch_y']
assert all(not x['automatable'] for x in p[573:3403])
print("PASS protected 3403 parameter definitions")
if '--skin' in sys.argv:
    d=json.loads((root/'art/TUI.json').read_text())['pageData']['tabs']
    assert [x['tabName'] for x in d]==['DECK','SCRATCH','SAMPLES','STUDIO','SETTINGS']
    for tab,first,width,tag in [(d[0],573,531,'deck'),(d[2],1635,883,'samples')]:
        widgets=tab['componentDefinition']['componentsData']
        for edge,off in [('lo',0),('hi',1)]:
            c=[x for x in widgets if x['componentData']['data'].get('image')==f'prec-{tag}-{edge}.png']
            assert c and len(c)%width==0
            assert {int(x['componentData']['data']['handleName'].split()[-1]) for x in c}==set(range(first+off,first+2*width,2))
            assert all(x['bounds']['acceptsHWFocus']=='No' for x in c)
    for i,tab in enumerate(d):
        touch=[x for x in tab['componentDefinition']['componentsData'] if x['componentData']['name']=='Precision waveform scratch surface']
        assert len(touch)==(2 if i==0 else 0)
        for x in touch:
            data=x['componentData']['data']
            assert data['xPositionHandle']=='ResetOnGestureEnd/Parameter 3401'
            assert data['yPositionHandle']=='ResetOnGestureEnd/Parameter 3402'
            assert x['bounds']['bounds']=='711 76 531 57'
    print("PASS five metallic tabs, precise waveform bindings and Deck-only scratch overlays")
