/* Live III in Notes mode. Channel and endpoints are learned from two taps.
 * A stationary finger can last indefinitely. Only a real last Note Off
 * starts the short grace period for adjacent notes in a single slide. */
enum { STRIP_OFF, STRIP_HOLD, STRIP_SNAP };
enum { STRIP_READY, STRIP_FIRST, STRIP_FIRST_UP, STRIP_LAST, STRIP_LAST_UP };
static const char *const strip_names[]={"Off","Hold","Snap Open"};

static inline float strip_open(const deck_t *d){return d->hamster?0.f:1.f;}
static inline int strip_range(const Strip *s,int ch,int note){
    return s->mode && s->channel==ch &&
        ((note>=s->bottom && note<=s->top)||(note>=s->top && note<=s->bottom));
}
static inline int strip_active(const Strip *s){
    return s->tracking && (s->held || s->release_at>0.);
}
/* A genuinely new fader input takes control immediately. Keep note ownership
   until the corresponding releases arrive, without reopening over that input. */
static inline void strip_external(deck_t *d,float position){
    Strip *s=&d->strip;
    s->tracking=0;s->left=0;s->release_at=0.;
    d->crossfade=position;
}
/* Interpolate only between strip targets. Follow the recent note spacing
   on short slides, bounded so a slow finger cannot create a long tail.
   Each new destination starts at the position reached on the last sample.
   A direct end tap, a sharp cut and the lift return keep the normal 16-frame
   de-click. Small glides into the ends on Smooth use the full fade. */
static void strip_move(deck_t*d,int key){
    Strip *s=&d->strip;
    float target=(float)(key-s->bottom)/(s->top-s->bottom);
    int sliding=s->tracking && (s->held || d->audio_clock-s->last_up<=.003*d->host_rate);
    int steps=abs(key-s->previous_key);
    s->release_at=0.;
    if(sliding && !steps)return;
    double dt=(d->audio_clock-s->last_note)/d->host_rate;
    s->previous_key=key;s->last_note=d->audio_clock;s->tracking=1;
    s->from=d->crossfade;s->goal=target;
    int gradual=sliding && steps<=2 && fabsf(target-s->from)<=.25f;
    float audible=d->hamster?1.f-target:target;
    if(target==s->from ||
       ((target==0.f || target==1.f) && (!gradual || !d->curve)) ||
       (!d->curve && audible<=d->cut_in)){
        s->left=0;d->crossfade=target;return;
    }
    /* 6-40 ms for neighbors, 8 ms for an isolated intermediate tap.
       Protect turntablist timing through the sharp curve's cut-in zone. */
    double span=gradual?fmin(.040,fmax(.006,dt)):.008;
    if(!d->curve && (audible<d->cut_in+.095f ||
                     (d->hamster?1.f-s->from:s->from)<d->cut_in+.095f))
        span=fmin(span,.006);
    s->total=s->left=(unsigned)(span*d->host_rate+.5);
}
static inline void strip_advance(deck_t*d){
    Strip *s=&d->strip;
    if(!--s->left){d->crossfade=s->goal;return;}
    float t=(float)(s->total-s->left)/(float)s->total;
    d->crossfade=s->from+(s->goal-s->from)*t;
}
static void strip_clear(deck_t *d,int open){
    Strip *s=&d->strip;
    float at=(s->left?s->goal:d->crossfade);
    if(open && s->mode==STRIP_SNAP && strip_active(s))at=strip_open(d);
    strip_external(d,at);s->held=0;
    memset(s->down,0,sizeof s->down);
}
static void strip_abort(deck_t *d){
    strip_clear(d,1);
    if(d->strip.phase){d->strip.phase=STRIP_READY;d->studio.revision++;}
}
/* Bank and shortcut maps respond on all channels. The active controller
   profile only reserves the channels to which each binding belongs. */
static void strip_used(const deck_t*d,unsigned char used[128],int all_profiles){
    const int ch=d->strip.channel;
    const uint16_t *bindings=all_profiles?d->strip_all_bindings:d->strip_bindings;
    const unsigned mask=ch?(1u<<(ch-1)):0xffffu;
    for(int i=0;i<128;i++)
        used[i]=(bindings[i]&mask)!=0 || occupied(d,-1,i) ||
                (i>=80 && i<=87) || (!d->bank_a_custom && (i==56 || (i>=64 && i<=76)));
    int cue[8];hot_midi_notes(d,cue);
    for(int j=0;j<8;j++)if(cue[j]>=0 && cue[j]<128)used[cue[j]]=1;
}
static int strip_overlap(const Strip*s,const unsigned char used[128]){
    int low=s->bottom<s->top?s->bottom:s->top;
    int count=abs(s->bottom-s->top)+1;
    return s->channel && memchr(used+low,1,count)!=NULL;
}
static int strip_conflict(const deck_t *d){
    unsigned char used[128];
    strip_used(d,used,0);
    return strip_overlap(&d->strip,used);
}
/* Run on assignment changes, not for every incoming note or audio slice. */
static void strip_recheck(deck_t*d){
    if(d->strip.mode && (!d->strip.channel || strip_conflict(d))){
        strip_abort(d);
        d->strip.mode=STRIP_OFF;
        d->studio.revision++;
    }
}
void vs_strip_profile(void*inst,const uint16_t active[128],const uint16_t all[128]){
    deck_t*d=inst;
    if(!memcmp(d->strip_bindings,active,sizeof d->strip_bindings) &&
       !memcmp(d->strip_all_bindings,all,sizeof d->strip_all_bindings))return;
    memcpy(d->strip_bindings,active,sizeof d->strip_bindings);
    memcpy(d->strip_all_bindings,all,sizeof d->strip_all_bindings);
    strip_recheck(d);d->studio.revision++;
}
static int strip_mapping(const deck_t*d){
    return d->map_mode || d->learning || d->b_learning || d->bank_a_learn_active || d->cut_learn_active;
}
#include "strip_auto_range.h"
static int strip_status(const deck_t*d,char*b,int n){
    const Strip*s=&d->strip;
    if(s->phase==STRIP_FIRST)return snprintf(b,n,"Tap bottom");
    if(s->phase==STRIP_FIRST_UP||s->phase==STRIP_LAST_UP)return snprintf(b,n,"Lift finger");
    if(s->phase==STRIP_LAST)return snprintf(b,n,"%s",s->retry?"Retry top":"Tap top");
    unsigned char used[128],all[128];strip_used(d,used,0);strip_used(d,all,1);
    if(!s->channel || strip_overlap(s,used)){
        int lo=0,hi=0,count=s->channel?abs(s->top-s->bottom)+1:16;
        int span=strip_suggest(all,count,&lo,&hi);
        if(!span)return snprintf(b,n,"%s",s->channel?"busy: no free range":"No free note range");
        /* Do not silently imply that a shortened range has the old number of
           positions. The host must change Number of Notes and relearn. */
        if(span<count)return snprintf(b,n,"busy %d-%d (%d notes)",lo,hi,span);
        if(!s->channel)return snprintf(b,n,"Try MIDI %d-%d",lo,hi);
        return snprintf(b,n,"%d-%d busy > %d-%d",s->bottom,s->top,lo,hi);
    }
    /* Keep intentional per-profile mappings working; warn that switching
       to another profile may disable this strip instead of stealing its note. */
    if(strip_overlap(s,all))return snprintf(b,n,"Ch%d %d-%d alt clash",s->channel,s->bottom,s->top);
    return snprintf(b,n,"Ch%d  %d-%d",s->channel,s->bottom,s->top);
}
static int strip_learn_note(deck_t*d,int ch,int key,int on){
    Strip*s=&d->strip;
    if(on){
        if(s->phase==STRIP_FIRST){
            s->first=key;s->learn_channel=ch;s->phase=STRIP_FIRST_UP;
        }else if(s->phase==STRIP_LAST){
            if(ch!=s->learn_channel||key==s->first)s->retry=1;
            else {s->last=key;s->phase=STRIP_LAST_UP;}
        }else return 1;
    }else if(ch==s->learn_channel && s->phase==STRIP_FIRST_UP && key==s->first){
        s->phase=STRIP_LAST;
    }else if(ch==s->learn_channel && s->phase==STRIP_LAST_UP && key==s->last){
        s->bottom=s->first;s->top=s->last;s->channel=ch;s->phase=STRIP_READY;
        /* A conflict is never armed, including when the user taps a mode later. */
        if(strip_conflict(d))s->mode=STRIP_OFF;
        else if(!s->mode)s->mode=STRIP_HOLD;
    }else return 0; /* release unrelated pads already held before learn */
    s->setup_end=d->audio_clock+30.*d->host_rate;
    d->studio.revision++;
    return 1;
}
/* Reserve only the learned channel and range. No secondary MIDI output:
 * the track records and replays the original notes, including their lengths. */
int vs_strip_note(void *inst,const unsigned char*m){
    const int kind=m[0]&0xf0;
    if((kind!=0x80 && kind!=0x90)||m[1]>127)return 0;
    deck_t *d=inst;Strip*s=&d->strip;
    const int key=m[1],ch=(m[0]&15)+1,on=kind==0x90 && m[2]!=0;
    if(s->phase)return strip_learn_note(d,ch,key,on);
    if(strip_mapping(d) || !strip_range(s,ch,key))return 0;
    if(on){
        strip_move(d,key);
        if(!s->down[key]){s->down[key]=1;s->held++;}
    }else if(s->down[key]){
        s->down[key]=0;
        if(!--s->held){
            s->last_up=d->audio_clock;
            if(s->tracking && s->mode==STRIP_SNAP)
                s->release_at=d->audio_clock+.003*d->host_rate;
        }
    }else return 0; /* Let pre-existing note owners receive their releases. */
    return 1;
}
static inline void strip_tick(deck_t*d){
    /* Only calibration expires. If the user leaves setup mid-learn, normal
       pad operation resumes. A performance can be held indefinitely. */
    if(d->strip.phase && d->audio_clock>=d->strip.setup_end){
        d->strip.phase=STRIP_READY;d->studio.revision++;
    }
    if(d->strip.release_at>0. && d->audio_clock>=d->strip.release_at){
        strip_external(d,strip_open(d));
    }
}
static void strip_store(const deck_t*d,vs_project_snapshot*c){
    const Strip*s=&d->strip;
    uint8_t *p=c->reserved_midi+2;
    memset(p,0,5);
    if(s->channel){
        p[0]=0x53;p[1]=s->mode;p[2]=s->channel;p[3]=s->bottom;p[4]=s->top;
        /* Save the intended final state, never a transient ramp position. */
        if(s->mode==STRIP_SNAP&&strip_active(s))c->controls[7]=strip_open(d);
        else if(s->left)c->controls[7]=s->goal;
    }
}
static void strip_load(deck_t*d,const vs_project_snapshot*c){
    Strip*s=&d->strip;memset(s,0,sizeof *s);
    const uint8_t*p=c->reserved_midi+2;
    if(c->version>=9 && p[0]==0x53 && p[1]<=STRIP_SNAP && p[2]>0 && p[2]<=16 &&
       p[3]<=127 && p[4]<=127 && p[3]!=p[4]){
        s->mode=p[1];s->channel=p[2];s->bottom=p[3];s->top=p[4];
    }
    d->studio.revision++;
}
