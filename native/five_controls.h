#pragma once
static int sel(deck_t*d){
    unsigned k=d->active_cue[d->slot];
    return k>=1&&k<=8?(int)k:d->slot>=8?d->slot-7:0;
}
static const char *gesture_name(int t){
    return t==92?"Push":t==93?"Pull":t>=88?(const char*[]){"User 1","User 2","User 3","User 4"}[t-88]:t>=56?battle[t-56].name:t>0?extended_patterns[t]:"Rest";
}
static int duration(int t){
    return t>=88?1:t>=56?battle[t-56].beats:t>=24?routines[t-24].beats:t>=21?2:1;
}
static double marker(deck_t*d,int slot,int c){
    sample_t*s=d->slots[slot];
    if(!s||!s->data||!(d->cue_valid[slot]&(1u<<c)))return 0;
    double z=d->cue_points[slot][c];return z<s->frames?z:0;
}
static void launch_custom(deck_t*d){
    Studio*v=&d->studio;
    v->playing_slot=v->memory;if(!(v->memory?v->m.extra[v->memory-1].count:v->m.count)){tell(v,"Create a scratch first");return;}
    if(!d->slots[d->slot]||!d->slots[d->slot]->data){tell(v,"Load a sample first");return;}
    trigger_pattern(d,0);clear_grip(d);v->playing=1;v->custom_at=0;v->preview_on=0;
    tell(v,"Playing gesture");
}
static void five_set(deck_t*d,const char*k,float z){
    Studio*v=&d->studio;Mix*m=&v->m;int c=sel(d);sample_t*s=d->slots[d->slot];
    int on=z>.5;int nn=(int)lrintf(z);v->revision++;
#define IS(a) (!strcmp(k,a))
    int idx=v->edit_index;
    if(IS("follow")){if(m->follow!=on)v->followed=0;m->follow=on;return;}
    if(IS("rate")){m->rate=nn;return;}
    if(IS("grid")){m->grid=nn;v->queued=0;return;}
    if(IS("swing")){m->swing=z;return;}
    if(IS("memory")){v->memory=nn;return;}
    if(IS("span")){m->span=nn;return;}
    if(IS("index")){v->edit_index=nn;return;}
    if(IS("speed")){m->speed[idx]=z;return;}
    if(IS("accel")){m->accel[idx]=z;return;}
    if(IS("gate")){m->gate[idx]=z;return;}
    if(IS("length")){m->len[idx]=z;return;}
    if(IS("wheel")){v->wheel=nn;return;}
    if(IS("dry")){v->dry=on;return;}
    if(IS("trim")){v->trim=on;return;}
    if(IS("holdfx")){v->holdfx=on;return;}
    if(!strncmp(k,"punch",5)){
        int fx=atoi(k+5);
        if(!on&&(!v->holdfx||v->fx!=fx))return;
        nn=on?(v->fx==fx&&!v->holdfx?0:fx):0;k="fx";
    }
    if(IS("depth")||IS("color")||IS("attack")||IS("release")||IS("return")||IS("add")||IS("erase")){
        if(!c){tell(v,"Select a cue first");return;}
        Edit*e=&m->edit[c-1];size_t len=strlen(e->name);
        if(IS("depth"))e->depth=z;
        if(IS("color"))e->color=nn;
        if(IS("attack"))e->attack=z;
        if(IS("release"))e->release=z;
        if(IS("return"))e->reset=on;
        if(IS("add")&&on&&len<9)e->name[len]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -_"[v->wheel];
        if(IS("erase")&&on&&len)e->name[len-1]=0;
        return;
    }
    if(IS("sync")){m->sync=on;v->synced=0;if(!on)d->bpm=v->manual;return;}
    if(IS("slip")){m->slip=on;v->slipping=0;return;}
    if(IS("momentum")){m->momentum=z;return;}
    if(IS("sensitivity")){m->sensitivity=z;return;}
    if(IS("amount")){v->amount=z;return;}
    if(IS("fx")){v->fx_age=0;v->fx=nn;v->delay_count=0;v->low[0]=v->low[1]=0;return;}
    if(IS("kit")){v->kit=nn;return;}
    if(IS("bars")){v->bars=nn;return;}
    if(!strncmp(k,"fav",3)){m->fav[atoi(k+3)]=nn;return;}
    if(!strncmp(k,"step",4)){m->beats[atoi(k+4)]=nn;return;}
    if(!strncmp(k,"hit",3)){if(on){stop_custom(v);int t=m->fav[atoi(k+3)];if(t>=88){v->memory=t-88;launch_custom(d);}else trigger_pattern(d,t);}return;}
    if(IS("start")||IS("end")||IS("level")||IS("tune")||IS("reverse")||IS("apply")||IS("listen")){
        if(!s||!s->data){tell(v,"Load a sample first");return;}
        if(!c){if(hot_target(d,1)!=d->slot){tell(v,"Select a cue first");return;}c=1;d->active_cue[d->slot]=1;}
        Edit*e=&m->edit[c-1];
        float lo=marker(d,d->slot,c)/s->frames;
        if(IS("start")){
            float to=e->to>0?e->to:1;
            float q=fminf(z,fmaxf(0,to-2.f/s->frames));
            d->cue_points[d->slot][c]=q*s->frames;d->cue_valid[d->slot]|=1u<<c;d->bank_a_revision++;
        }else if(IS("end"))e->to=fminf(1,fmaxf(z,lo+2.f/s->frames));
        else if(IS("level"))e->db=z;
        else if(IS("tune"))e->st=roundf(z);
        else if(IS("reverse"))e->back=on;
        if(IS("start")||IS("end")||IS("reverse")||on){
            if(IS("apply")||IS("listen")||IS("start")||IS("reverse")){
                stop_custom(v);cue_jump(d,c);
                if(IS("listen"))v->listen=1;
            }
        }
        return;
    }
    if(!on)return;
    if(IS("capture")){freeze_clip(v,d->bpm);return;}
    if(IS("preview")){if(v->preview_on){v->preview_on=0;return;}
        if(v->frozen||freeze_clip(v,d->bpm)){v->preview=0;v->preview_on=1;}return;}
    if(IS("save_clip")||IS("save_kit")||IS("load_kit")){
        if(v->job){tell(v,"Storage busy");return;}
        if(IS("save_clip")&&!v->frozen){tell(v,"Capture first");return;}
        v->job=IS("save_clip")?1:IS("save_kit")?2:3;tell(v,"Working...");return;
    }
    if(IS("make")){make_stroke(v,d->bpm);return;}
    if(IS("play")){stop_custom(v);launch_custom(d);return;}
    if(IS("edit_play")){
        stop_custom(v);v->sequence=1;v->sequence_at=0;v->beat=-1;tell(v,"Routine playing");return;
    }
    if(IS("halt")||IS("clear")){stop_custom(v);trigger_pattern(d,0);if(IS("clear"))memset(m->beats,0,sizeof m->beats);tell(v,"Ready");return;}
    if(IS("reset")){d->curve=d->hamster=0;d->cut_in=.035f;m->momentum=.65;m->sensitivity=.8;return;}
}
static int five_get(deck_t*d,const char*k,char*b,int n){
    Studio*v=&d->studio;Mix*m=&v->m;int c=sel(d);sample_t*s=d->slots[d->slot];Edit e=m->edit[c?c-1:0];
    double secs=s?s->frames/(double)SR:0,mark=marker(d,d->slot,c?c:1);
    Clip*f=&v->clips[v->live^1];
#define RET(...) return snprintf(b,n,__VA_ARGS__)
#define VAL(a) RET("%.8f",(double)(a))
    if(IS("sync"))VAL(m->sync);
    if(IS("sync_state"))RET("%s",m->sync?(v->synced?"SYNC":"NO CLK"):"SYNC");
    if(IS("slip"))VAL(m->slip);
    if(IS("momentum"))VAL(m->momentum);
    if(IS("sensitivity"))VAL(m->sensitivity);
    if(IS("reverse"))VAL(e.back);
    if(IS("amount"))VAL(v->amount);
    if(IS("fx"))VAL(v->fx);
    if(IS("bars"))VAL(v->bars);
    if(IS("kit"))RET("%d",v->kit);
    if(IS("start"))VAL(secs?mark/(secs*SR):0);
    if(IS("end"))VAL(e.to);
    if(IS("level"))VAL(e.db);
    if(IS("tune"))VAL(e.st);
    if(IS("start_text"))RET("%.3f s",mark/SR);
    if(IS("end_text"))RET("%.3f s",secs*e.to);
    if(IS("level_text"))RET("%+.1f dB",e.db);
    if(IS("tune_text"))RET("%+.0f st",e.st);
    if(IS("duration"))RET("%.3f s",secs);
    if(IS("custom")){int i=v->memory-1;int count=i<0?m->count:m->extra[i].count;
        RET(count?"%.2f beats":"Empty slot",i<0?m->length:m->extra[i].length);}
    if(IS("follow"))VAL(m->follow);
    if(IS("transport"))RET("%s",!m->follow?"Independent":!v->seen?"No host clock":v->transport?"MPC playing":"MPC stopped");
    if(IS("rate"))VAL(m->rate);
    if(IS("grid"))VAL(m->grid);
    if(IS("swing"))VAL(m->swing);
    if(IS("memory"))VAL(v->memory);
    if(IS("span"))VAL(m->span);
    if(IS("index"))VAL(v->edit_index);
    if(IS("speed"))VAL(m->speed[v->edit_index]);
    if(IS("accel"))VAL(m->accel[v->edit_index]);
    if(IS("gate"))VAL(m->gate[v->edit_index]);
    if(IS("length"))VAL(m->len[v->edit_index]);
    if(IS("dry"))VAL(v->dry);
    if(IS("trim"))VAL(v->trim);
    if(IS("holdfx"))VAL(v->holdfx);
    if(IS("depth"))VAL(e.depth);
    if(IS("color"))VAL(e.color);
    if(IS("attack"))VAL(e.attack);
    if(IS("release"))VAL(e.release);
    if(IS("return"))VAL(e.reset);
    if(IS("wheel"))VAL(v->wheel);
    if(IS("letter"))RET("%c","ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -_"[v->wheel]);
    if(IS("alias"))RET("%s",e.name[0]?e.name:"File name");
    if(!strncmp(k,"paint",5))VAL(m->edit[atoi(k+5)].color);
    if(!strncmp(k,"punch",5))VAL(v->fx==atoi(k+5));
    if(!strncmp(k,"favorite",8))RET("%s",gesture_name(m->fav[atoi(k+8)]));
    if(IS("current_tempo"))RET("%.1f BPM",d->bpm);
    if(IS("status"))RET("%s",v->msg);
    if(IS("timing")){
        if(v->frozen)RET("Clip   %.2f s",f->n/f->rate);
        RET("%d bars   %.2f s",1<<v->bars,240.*(1<<v->bars)/d->bpm);
    }
    if(IS("active")){if(c)RET("A%02d",c);RET("S%02d",d->base_slot+1);}
    if(IS("cue_no"))VAL(c);
    if(IS("chosen"))RET("%s",s&&s->data?s->name:"Tap Import");
    if(IS("clock"))RET("00:%06.3f",d->head/SR);
    if(IS("fader_state"))RET("%s",(d->hamster?1-vs_fader_display(d):vs_fader_display(d))<=d->cut_in?"CUT":"OPEN");
    if(IS("cursor"))VAL(sample_position(d));
    if(!strncmp(k,"lit",3))VAL(c==atoi(k+3)+1);
    if(!strncmp(k,"short",5)){
        int j=atoi(k+5)+1,t=hot_target(d,j);sample_t*q=d->slots[t];
        if(!q||!q->data||((t<8)&&!(d->cue_valid[t]&(1u<<j))))RET("Cue %d",j);
        if(m->edit[j-1].name[0])RET("%s",m->edit[j-1].name);
        const char*ext=strrchr(q->name,'.');int len=ext?(int)(ext-q->name):(int)strlen(q->name);
        if(len>9)len=9;
        while(len>0&&((unsigned char)q->name[len]&192)==128)len--;
        RET("%.*s",len,q->name);
    }
    if(!strncmp(k,"fav",3))RET("%d",m->fav[atoi(k+3)]);
    if(!strncmp(k,"info",4)){
        int t=m->fav[atoi(k+4)],len=duration(t);
        RET("%02d  /  %d %s",t,len>=4?len/4:len,len>=4?(len==4?"bar":"bars"):(len==1?"beat":"beats"));
    }
    if(!strncmp(k,"step",4))RET("%d",m->beats[atoi(k+4)]);
    if(!strncmp(k,"peak",4))VAL(v->frozen?bin_level(f,atoi(k+4)):0);
    RET("0");
#undef VAL
#undef RET
#undef IS
}
int five_fav(void*p,int i){return ((deck_t*)p)->studio.m.fav[i];}
int five_sync(void*p){return ((deck_t*)p)->studio.m.sync;}
unsigned five_rev(void*p){return ((deck_t*)p)->studio.revision;}
void five_tempo(void*p,double tempo){
    deck_t*d=p;Studio*v=&d->studio;
    int ok=tempo>=40&&tempo<=240;
    if(v->synced!=ok||fabs(d->bpm-(ok?tempo:v->manual))>.001)v->revision++;
    v->synced=ok;d->bpm=ok?(float)tempo:v->manual;
}
const char*five_name(void*p,int i,int step){
    Studio*v=&((deck_t*)p)->studio;
    return gesture_name(step?v->m.beats[i]:v->m.fav[i]);
}

