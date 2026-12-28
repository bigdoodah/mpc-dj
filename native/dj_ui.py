#!/usr/bin/env python3
"""Add the controller page to the released MPC skin without regenerating other pages."""
from make_skin_m7g import D, W, H, Image, ImageDraw, F, txt, rounded, btn, value, blank_bg
import json

def main():
    native = D.parent
    params_path = native/'params.json'
    params = json.loads(params_path.read_text())
    defs = []
    def choices(key, title, options, default=0, momentary=False):
        defs.append(dict(key=key, name=title, options=options, default=options[default],
                         automatable=False, **({'momentary':True} if momentary else {})))
    choices('dj_profile', 'DJ Profile', ['Profile 1','Profile 2','Profile 3','Profile 4'])
    choices('dj_target', 'DJ Target', ['Jog','Touch','Crossfader','Play','Stop','Cue 1','Cue 2','Cue 3','Cue 4','Cue','Cue 5','Cue 6','Cue 7','Cue 8'])
    for key in ('learn','clear','save','cancel'):
        choices('dj_'+key,'DJ '+key.title(),['Off','On'],momentary=True)
    choices('dj_mode','Jog Format',['Absolute Wrap','Relative Twos','Relative Offset','Relative Sign','Absolute Linear'])
    defs.append(dict(key='dj_sensitivity',name='Jog Sensitivity',min=0.125,max=8,default=1,automatable=False))
    choices('dj_invert','Jog Direction',['Normal','Reverse'])
    for key,title in [('dj_status','Learn Status'),('dj_binding','Assignment')]:
        defs.append(dict(key=key,name=title,min=0,max=1,default=0,automatable=False,display='string'))
    params = [p for p in params if not p['key'].startswith('dj_') and p['key'] not in {f'hot_{kind}{i}' for kind in ('cue','midi') for i in range(5,9)}]+defs
    params += [dict(key=f'hot_cue{i}',name=f'Hot Cue {i}',options=['Off','On'],default='Off',automatable=False,momentary=True) for i in range(5,9)]
    params += [dict(key=f'hot_midi{i}',name=f'Cue {i} MIDI Note',min=0,max=1,default=0,display='string',type='readout',automatable=False,poll=False) for i in range(5,9)]
    params_path.write_text(json.dumps(params,indent=2)+'\n')
    (native/'params.lock').write_text(''.join(p['key']+'\n' for p in params))
    p = {x['key']: i for i,x in enumerate(params)}
    im=Image.new('RGBA',(W,H),'#171d20')
    d=ImageDraw.Draw(im)
    txt(d,(48,28),'MPC DJ  /  MIDI CONTROLLER',31,'#f6db9c',True)
    txt(d,(48,77),'Route controller MIDI to this track on channels 1–15. Channel 16 is for Scratch Capture replay.',17,'#aabec2')
    for x,y,w,h,title in [(48,124,565,325,'ASSIGN CONTROLS'),(635,124,597,325,'JOG RESPONSE'),(48,469,1184,108,'PROFILE')]:
        rounded(d,(x,y,x+w,y+h),14,'#242e32','#927548',2)
        txt(d,(x+20,y+14),title,19,'#f6db9c',True)
    for x,y,s in [(70,194,'CONTROL'),(70,248,'ASSIGNED'),(70,352,'STATUS'),(659,194,'FORMAT'),
                  (659,246,'SENSITIVITY'),(659,310,'DIRECTION')]:
        txt(d,(x,y),s,15,'#aabec2',True)
    txt(d,(659,385),'Choose the controller’s format, then turn the jog both ways.',15,'#aabec2')
    txt(d,(373,489),'Save to keep this profile after restarting. Slot 1 opens by default.',16,'#aabec2')
    im.save(D/'dj_midi_panel.png')
    items=[]
    def label(key,x,y,w,h=34):items.append(value(p['dj_'+key],x,y,w,h,key,20))
    def button(name,key,x,y,w=110,group=1,index=1):
        asset='djm_'+key
        for on in (False,True):
            b=Image.new('RGBA',(w,42),(0,0,0,0));bd=ImageDraw.Draw(b)
            rounded(bd,(1,1,w-2,40),8,'#87531f' if on else '#182328','#d5ae62' if on else '#526970',2)
            bd.text((w/2,21),name,anchor='mm',font=F(15,True),fill='#fff1c9')
            b.save(D/f'{asset}_{"on" if on else "off"}.png')
        items.append(btn(name,p['dj_'+('invert' if key.startswith('direction') else key)],x,y,w,42,asset,group,index))
    def step(key,title,x,y,w,h):
        # Same GenericLegacy control used for an enumerated parameter on the released skin.
        from make_skin_m7g import knb
        items.append(knb(title,p['dj_'+key],x,y,w,h))
    for key,y in [('target',182),('mode',182),('sensitivity',234)]:
        x=212 if key=='target' else 823
        step(key,key,x,y,52,50);label(key,x+67,y+8,300)
    label('binding',212,238,373)
    label('status',165,342,428)
    button('LEARN','learn',70,290)
    button('CLEAR','clear',190,290)
    button('CANCEL','cancel',310,290)
    button('NORMAL','direction_normal',823,294,126,2,1)
    button('REVERSE','direction_reverse',960,294,126,2,2)
    step('profile','Profile',70,506,52,50);label('profile',138,514,195)
    button('SAVE PROFILE','save',1000,507,209)
    tui=D/'TUI.json'; obj=json.loads(tui.read_text()); data=obj['pageData']
    data['tabs']=[t for t in data['tabs'] if t['tabName']!='DJ MIDI']
    data['tabs'].append({'version':1,'tabName':'DJ MIDI','fnKeyIndex':5,'fnKeySubIndex':0,
      'componentDefinition':{'version':2,'actions':[],'backgroundData':blank_bg('dj_midi_panel.png'),
        'ignoreMousePresses':False,'disableCoarseDataWheel':False,'componentsData':items},'qlinkBoundsData':[]})
    data['replacementStrings']=[r for r in data['replacementStrings']
                               if int(r['key'].split()[-1])<p['dj_profile']]
    data['replacementStrings'] += [dict(key=f'Parameter {p[x["key"]]}',value=x['options']) for x in params[p['dj_profile']:] if 'options' in x]
    tui.write_text(json.dumps(obj,indent=2)+'\n')
    qpath=D/'Q-Links.json';q=json.loads(qpath.read_text()); m=q['Screen Mode Q-Links']['map']
    m[:]=[e for e in m if e['Tab']!=6]
    ids=[p['dj_'+x] for x in ('profile','target','mode','sensitivity','invert','learn','clear','save','cancel')]
    m.append({'Tab':6,'SubTab':1,'Bank Direction':'Row','Q-Links':
             {f'Q-Link {i+1}':ids[i] if i<len(ids) else -1 for i in range(16)}})
    qpath.write_text(json.dumps(q,indent=2)+'\n')
if __name__=='__main__':
    main()
