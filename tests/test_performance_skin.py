import json
from pathlib import Path
p=Path(__file__).resolve().parents[1]/'native'
ui=json.loads((p/'skin_m7g'/'TUI.json').read_text())
params=json.loads((p/'params.json').read_text())
assert len(params)==182
assert [x['key'] for x in params[74:82]]==[f'pattern_tap{i}' for i in range(8)]
assert all(x.get('momentary') and not x.get('automatable') for x in params[74:82])
assert len(ui['pageData']['tabs'])==9
main=ui['pageData']['tabs'][0]['componentDefinition']['componentsData']
named={entry['componentData']['name']:entry for entry in main}
assert 'cue' in named
assert named['cue']['componentData']['data']['handleName']=='Parameter 11'
fader=named['Instant-position touch crossfader']['componentData']
assert fader['type']=='XYPad' and fader['data']['xPositionHandle']=='Parameter 7'
assert fader['data']['yPositionHandle'].startswith('Fixed/')
assert not any('Pattern tap' in key or 'pattern_touch' in key or 'bigpat' in key for key in named)
assert 'Active scratch technique' in named
assert named['Active scratch technique']['componentData']['data']['handleName']=='Parameter 97'
from PIL import Image
skin=p/'skin_m7g'
for entry in main:
    d=entry['componentData']['data']
    for k in ('image','onImage','offImage','thumbImage','filmStrip'):
        if k in d and d[k] and not (skin/d[k]).is_file():
            raise AssertionError(f'missing {d[k]}')
assert not any('wave main' in k.lower() or 'waveform scratch' in k.lower() for k in named)
assert Image.open(skin/'crossfader_cap.png').size==(40,52)
assert Image.open(skin/'crossfader_cap.png').size==(40,52)
print('PASS: clean main deck, dedicated 4x4 BANK A PATS, instant XY fader, cues, preserved params')

assert named['set_cue']['componentData']['data']['handleName']=='Parameter 82'
assert named['Hold-to-play CUE (experimental touch release)']['componentData']['data']['handleName']=='ResetOnGestureEnd/Parameter 83'
for i in range(1,5):
    assert named['hot'+str(i)]['componentData']['data']['handleName']=='Parameter '+str(84+i)
assert [pp['key'] for pp in params[90:96]]==['browse_quick'+str(i) for i in range(1,7)]
assert [pp['key'] for pp in params[98:111]]==['pattern_hold'+str(i) for i in range(1,14)]
assert [pp['key'] for pp in params[111:117]]==[f'pattern_tap{i}' for i in range(8,14)]
assert params[96]['key']=='modwheel_mode' and params[97]['key']=='pattern_ext'
pats=ui['pageData']['tabs'][1]
assert pats['fnKeyIndex']==1 and pats['fnKeySubIndex']==0 and pats['tabName']=='PATS'
assert ui['pageData']['tabs'][2]['tabName']=='CUTS' and ui['pageData']['tabs'][2]['fnKeySubIndex']==1
entries=pats['componentDefinition']['componentsData']
pad_widgets=[e for e in entries if e['componentData']['name'].startswith('bankpad') or e['componentData']['name'].startswith('Bank A pad')]
assert len(pad_widgets)==16
expected=[13,14,15,16,9,10,11,12,5,6,7,8,1,2,3,4]
for entry,n in zip(pad_widgets,expected):
    name=entry['componentData']['name']
    assert name==f'bankpad{n:02d}' or f'pad {n:02d}' in name, (n,name)
    data=entry['componentData']['data']
    if n<=13:
        ix=74+n if n<=7 else 111+n-8
        assert data['handleName']==f'Parameter {ix}'
        assert data['gestureBehaviour']=='Instant'
    elif n==14: assert data['handleName']=='Parameter 139'
    elif n==15: assert data['handleName']=='Parameter 11'
    else: assert data['handleName']=='ResetOnGestureEnd/Parameter 83'
    for attr in ('onImage','offImage'):
        assert (skin/data[attr]).is_file(),data[attr]
assert named['modfader']['componentData']['data']['handleName']=='Parameter 96'
assert named['modscratch']['componentData']['data']['handleName']=='Parameter 96'


# Advanced audio tuning is on its own page, never on live M7G deck.
audio=next(t for t in ui['pageData']['tabs'] if t['tabName']=='AUDIO')
assert audio['tabName']=='AUDIO' and audio['fnKeyIndex']==4 and audio['fnKeySubIndex']==0
handles=[c['componentData']['data'].get('handleName') for c in audio['componentDefinition']['componentsData']]
assert 'Parameter 117' not in handles and 'Parameter 118' in handles
assert not {'reserved_117','cut_in'}.intersection(named)

# A static full-size groove texture with a narrower, 80-step rotating label.
import re
record=named['WAV-synced MPC DJ record']
data=record['componentData']['data']
assert data['numFrames']==80 and data['handleName']=='Parameter 46'
assert record['componentData']['type']=='Image' and data['imageType']=='FilmStrip'
assert Image.open(skin/data['image']).size==(96,7680)
assert named['MPC DJ vinyl grooves']['bounds']['bounds']=='28 32 532 532'
assert main.index(record)<main.index(named['Vinyl XY scratch surface'])
sheet=Image.open(skin/data['image']).convert('RGBA')
assert sheet.getpixel((48,22))!=sheet.getpixel((48,96*40+22))
assert re.search(r'#define VS_PLATTER_FRAMES 80\b',(p/'sc1000'/'platter.h').read_text())
for i in range(1,5):
    cue=named[f'hot{i}']
    _,_,w,h=map(int,cue['bounds']['bounds'].split())
    assert w>=100 and h>=55
    assert Image.open(skin/cue['componentData']['data']['offImage']).size==(w,h)
    assert named[f'Cue {i} MIDI note']['componentData']['data']['handleName']==f'Parameter {151+i}'
assert params[151]['key']=='sample_position' and params[151]['automatable']
qlinks=json.loads((skin/'Q-Links.json').read_text())
tabs=ui['pageData']['tabs']
assert [t['tabName'] for t in tabs]==['M7G','PATS','CUTS','LEARN','IMPORT','BANKS','TAKES','AUDIO','DJ MIDI']
rows=qlinks['Screen Mode Q-Links']['map']
assert [(r['Tab'],r['SubTab']) for r in rows]==[(t['fnKeyIndex']+1,t['fnKeySubIndex']+1) for t in tabs]
for m in [r['Q-Links'] for r in rows]+[qlinks['Program Mode Q-Links']]:
    assert not {38,39,47,151}.intersection(m.values())
for t in tabs:
    for c in t['componentDefinition']['componentsData']:
        assert not any(re.search(r'Parameter (38|39|47|151)\b',str(v)) for v in c['componentData']['data'].values())
print('PASS: removed diagnostic and waveform pages, no orphaned Q-Links')

mark=named['WAV-synced cue marks']
assert mark['componentData']['data']['handleName']==data['handleName']=='Parameter 46'
assert mark['bounds']['acceptsHWFocus']==record['bounds']['acceptsHWFocus']=='No'
assert main.index(mark)<main.index(record)<main.index(named['Vinyl XY scratch surface'])
assert Image.open(skin/'tape_strip.png').size==(96,7680)
# Verify all three visual centers from actual packaged bounds, not from the
# art preview. The Image widgets scale the atlases to those bounds.
def center(entry):
    x,y,w,h=map(int,entry['bounds']['bounds'].split())
    return x+w/2,y+h/2

assert mark['componentData']['type']=='Image'
assert mark['componentData']['data']['imageType']=='FilmStrip'
assert record['bounds']['bounds']=='183 187 222 222'
assert mark['bounds']['bounds']=='60 64 468 468'
assert center(mark)==center(record)==center(named['MPC DJ vinyl grooves'])==(294,298)
print('PASS: centered display widget bounds and unchanged touch layering')

assert named['take_arm']['componentData']['data']['handleName']=='Parameter 162'
assert named['take_end']['componentData']['data']['handleName']=='Parameter 163'
takes=next(t for t in ui['pageData']['tabs'] if t['tabName']=='TAKES')
assert (takes['fnKeyIndex'],takes['fnKeySubIndex'])==(3,1)
