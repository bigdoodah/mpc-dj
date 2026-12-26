import json,pathlib
p=pathlib.Path(__file__).parent
a=json.loads((p/'params.json').read_text())[:357]
def put(k,lo=0,hi=1,d=0,**kw):
 a.append(dict(key="dj5_"+k,name=k.replace('_',' ').title()[:15],min=lo,max=hi,default=d,automatable=False,**kw))
def tap(k):put(k,momentary=True)
def label(k):put(k,display='string')
for k in ['sync','slip','reverse']: put(k)
put('momentum',d=.65);put('sensitivity',d=.8)
put('start');put('end',d=1);put('level',-24,12,0);put('tune',-12,12,0)
put('bars',0,3,2);put('fx',0,3,0);put('amount',d=.35);put('kit',1,16,1)
for k in 'apply listen reset capture preview save_clip save_kit load_kit make play edit_play halt clear'.split():tap(k)
for k in 'active clock status timing fader_state sync_state duration chosen start_text end_text level_text tune_text custom current_tempo'.split():label(k)
for j in range(8):label('short'+str(j))
for j in range(16):tap('hit'+str(j))
for j in range(16):put('fav'+str(j),1,87,1)
for j in range(16):put('step'+str(j),0,88)
for j in range(32):put('peak'+str(j))
for j in range(8):put('lit'+str(j))
put('cursor')
put('cue_no',0,8)
for j in range(16):label('info'+str(j))
put('rate',0,2,1);put('grid',0,4);put('swing',0,66);put('depth',.1,3,1)
put('attack',0,100);put('release',0,200);put('return');put('color',0,7)
put('dry');put('trim'); put('memory',0,3);put('span',0,3);put('index',0,15)
put('speed',.05,3,1);put('accel',-1,1);put('gate',0,1,1);put('length',.05,1,1);put('holdfx')
put('wheel',0,38);tap('add');tap('erase');label('letter');label('alias')
for j in range(8):put('paint'+str(j),0,7)
for j in range(1,9):put('punch'+str(j))
for j in range(16):label('favorite'+str(j))
put("follow",d=1);label("transport")
# Keep every existing index. The choice travels with the instance.
a.append(dict(key="dj5_bend_mode",name="Pitch wheel",options=["Off","Pitch Fader","Pitch Nudge"],default="Off",automatable=False))
a.append(dict(key="dj5_strip_mode",name="Strip release",options=["Off","Hold","Snap Open"],default="Off",automatable=False))
tap("strip_learn");tap("strip_cancel");label("strip_status")
# Append display-only values. The existing 573 definitions remain byte-for-byte.
assert len(a)==573
for view,num in [('deck',531),('samples',883)]:
 for col in range(num):
  for edge in ('lo','hi'):
   a.append(dict(key=f'precision_{view}_{col:03d}_{edge}',name=f'P {view[0].upper()}{col:03d} {edge}',min=0,max=1,default=.5,automatable=False))
# Non-automatable gesture input; existing scratch MIDI captures the resulting motion.
a += [dict(key="wave_touch_x",name="Wave touch X",min=0,max=1,default=.5,automatable=False),
      dict(key="wave_touch_y",name="Wave touch Y",min=0,max=1,default=0,automatable=False)]
for i in a:
 if i['key']=='dj5_fx':i['max']=8
 if i['key'].startswith('dj5_step'):i['max']=93
 if i['key'].startswith('dj5_fav'):i['max']=91
 if i['key']=='dj_target':i['options']=i['options'][:14]+['Echo','Low pass','High pass','Vinyl brake','Backspin','Beat repeat','Tape stop','Vinyl wear']

(p/'params.json').write_text(json.dumps(a,indent=2)+'\n')
(p/'params.lock').write_text(''.join(r['key']+'\n' for r in a))
(p/'five_index.h').write_text('#pragma once\n'+''.join(f'#define DJ_{r["key"][4:].upper() if i!=379 else "PLAY_CUSTOM"} {i}\n' for i,r in enumerate(a) if 357<=i<573))
print(len(a))

