#!/usr/bin/env python3
import json,pathlib
P=pathlib.Path(__file__).resolve().parent
params=json.loads((P/'params.json').read_text())
rows=[]
text=['/* Generated from params.json. Do not edit manually. */', '#pragma once', '#define VS_PARAM_COUNT %d'%len(params),
 'typedef struct {const char*key; const char*name; float minval,maxval,defval,default_norm; const char* const *choices; int nchoices,is_text,integer,momentary,automatable;} vs_param;']
for i,p in enumerate(params):
    if 'options' in p:
        text.append(f'static const char*const CHOICES_{i}[]='+json.dumps(p['options']).replace('[','{').replace(']','}')+';')
for i,p in enumerate(params):
    key=p['key']; name=p['name']; opts=p.get('options')
    if opts:
        mn,mx=0,len(opts)-1; default=float(opts.index(p['default'])); defnorm=default/(mx or 1);cho=f'CHOICES_{i}';n=len(opts);integer=1
    else:
        mn=p['min'];mx=p['max'];default=p.get('default',mn);defnorm=(default-mn)/(mx-mn) if mx!=mn else 0;cho='NULL';n=0;integer=int(mn==int(mn) and mx==int(mx) and ('slot' in key or key in ('bank_number','browse_up','browse_open','browse_prev','browse_next','browse_load','browse_cursor')))
    rows.append('{%s,%s,%sf,%sf,%sf,%sf,%s,%d,%d,%d,%d,%d}'%(json.dumps(key),json.dumps(name),float(mn),float(mx),float(default),float(defnorm),cho,n, int(p.get('display')=='string'),integer,int(p.get('momentary',False)),int(p.get('automatable',True))))
text.append('static const vs_param VS_PARAMS[VS_PARAM_COUNT]={\n '+',\n '.join(rows)+'\n};')
(P/'param_table.h').write_text('\n'.join(text)+'\n')
print('Generated',len(params),'parameters')
