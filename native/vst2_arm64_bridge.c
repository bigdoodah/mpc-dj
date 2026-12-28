/* Vinyl Scratch G2 - small independent VST2-to-engine bridge.
 * Experimental fallback build for MPC Live III / Gen2, not Akai-tested.
 * License: MIT (see project LICENSE).
 */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE 1
#endif
#include <stdint.h>
#include <unistd.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include <dlfcn.h>
#include <pthread.h>
#include <stdatomic.h>
#include <time.h>
#include "engine.h"
#include "live_timing.h"
#include "param_table.h"
#include "overview.h"
extern void vs_overview_copy(const void*,float*);
#include "five_index.h"
int five_transport(void*,int,int,double,int,double);
int five_fav(void*,int);
unsigned five_rev(void*);
void five_worker(void*,pthread_mutex_t*);
const char*five_name(void*,int,int);
typedef struct {double pos,rate,ns,ppq,tempo,bar,cycle0,cycle1; int32_t num,den,smpte,fps,next,flags;} ClockInfo;
#include "vs_project_state.h"
int five_unchanged(const Mix*);
#include "sc1000/platter.h"
#include "sc1000/automation.h"
#include "sc1000/phrases.h"
#include "scratch_midi.h"
#include "raw_touch.h"
#include "dj_mapping.h"
extern int vs_dj_grab(void*);
extern void vs_dj_delta(void*,double);
extern void vs_dj_release(void*,int);
extern void vs_dj_fader(void*,double);
extern float vs_deck_pitch(const void*);
extern void vs_release_controllers(void*);
extern int vs_strip_note(void*,const unsigned char*);
extern void vs_strip_profile(void*,const uint16_t*);
extern void vs_deck_set_pitch(void*,float);
enum {
    DJP_PROFILE=171,DJP_TARGET,DJP_LEARN,DJP_CLEAR,DJP_SAVE,DJP_CANCEL,
    DJP_MODE,DJP_SENSITIVITY,DJP_INVERT,DJP_STATUS,DJP_BINDING
};
enum { FILE_LIGHT=OVERVIEW_BASE+OVERVIEW_COLS, FILE_ROWS=6 };
_Static_assert(DJP_BINDING==181 && DJ_BEND_MODE==568 && DJ_STRIP_MODE==569 && DJ_STRIP_STATUS==572 && VS_PARAM_COUNT==FILE_LIGHT+FILE_ROWS,"DJ parameter indexes changed");

#define VS_RAW_NAME "MPC DJ"
void vs_raw_platter(void*,int,double,double,double);

typedef struct AEffect AEffect;
typedef intptr_t (*audioMasterCallback)(AEffect*,int32_t,int32_t,intptr_t,void*,float);
struct AEffect {
    int32_t magic;
    intptr_t (*dispatcher)(AEffect*,int32_t,int32_t,intptr_t,void*,float);
    void (*process)(AEffect*,float**,float**,int32_t);
    void (*setParameter)(AEffect*,int32_t,float);
    float (*getParameter)(AEffect*,int32_t);
    int32_t numPrograms,numParams,numInputs,numOutputs,flags;
    intptr_t resvd1,resvd2;
    int32_t initialDelay,realQualities,offQualities;
    float ioRatio;
    void *object,*user;
    int32_t uniqueID,version;
    void (*processReplacing)(AEffect*,float**,float**,int32_t);
    void (*processDoubleReplacing)(AEffect*,double**,double**,int32_t);
    char future[56];
};
typedef struct { int offset; unsigned char data[3]; } vs_midi_event;
typedef struct {
    mpc_engine_t const *api;
    void *deck;
    pthread_mutex_t lock;
    audioMasterCallback master;
    AEffect *fx;
    VSRawReader raw;
    VSMidiOut midi_out;
    int tap_phase,screen_cut,screen_hold;
    /* Only a real change on parameter 7 arms this lane. The read-only cap,
       project recall and incoming CC110 never set it. Protected by lock. */
    int touch_fader_pending;
    float touch_fader_value;
    /* Pitch replay and outgoing touch data must remain independent. */
    unsigned pitch_in, pitch_pending;
    uint8_t pitch_out[4];
    float midi_lane[VS_AUTO_COUNT];
    unsigned midi_high[3],midi_start_parts;
    int midi_held;
    DJMap dj[DJ_PROFILES], dj_writes[DJ_PROFILES];
    char dj_path[DJ_PROFILES][4096];
    unsigned dj_pending,dj_revision;
    int dj_slot,dj_target,dj_learn,dj_touch,dj_fader_dirty;
    uint64_t dj_deadline;
    char dj_status[24];
    pthread_t display_thread;
    _Atomic int display_stop;
    int display_started;
    _Atomic int lit_row;
    _Atomic float overview[OVERVIEW_COLS];
    float values[VS_PARAM_COUNT];
    float auto_lane[VS_AUTO_COUNT],auto_echo[VS_AUTO_COUNT];
    uint64_t auto_frames,auto_echo_until[VS_AUTO_COUNT],auto_rate_at,auto_fader_at;
    unsigned auto_dirty;
    unsigned long long auto_grab;
    int auto_writing,auto_tail;
    int sample_rate;
    int block_size;
    vs_midi_event events[512];
    int event_count;
    int refresh_pending;
    int refresh_frames;
    int refresh_repeats;
    /* In the official MPC SDK, momentary controls reset AND notify their host.
     * Defer the notification until after the host's setParameter callback;
     * calling audioMasterAutomate reentrantly can trap the UI thread. */
    struct { int i; float v; double stamp; union {char value[48]; VSRawPoint raw;}; } controls[64];
    _Atomic unsigned read_pos,write_pos,writing,rendering;
    _Atomic unsigned char pending_reset[VS_PARAM_COUNT];
    _Atomic int pending_motor; /* -1 = no update, 0/1 = motor state */
    _Atomic int pending_pattern; /* -1 = no change, otherwise legacy 0..7 */
    int cap_frame,cap_elapsed,cap_gated;
    int spin_frame, spin_elapsed; /* throttle display callbacks in audio-frame time */
    _Atomic int expected_pattern_echo[2]; /* 1, 97: host may echo our UI indicator */
    _Atomic uint64_t expected_pattern_echo_until[2];
    vs_project_snapshot chunk; /* stable host-visible pointer for effGetChunk */
} vs_instance;
static _Thread_local vs_instance *auto_notify;
static float clamp01(float v){return v<0?0:v>1?1:v;}
static uint64_t mono_ms(void){
    struct timespec t={0};
    clock_gettime(CLOCK_MONOTONIC,&t);
    return (uint64_t)t.tv_sec*1000ULL+(uint64_t)t.tv_nsec/1000000ULL;
}
static int echo_slot(int i){return i==1?0:(i==97?1:-1);}
/* Host automation is an outbound DISPLAY update, not a user press. Its
 * subsequent setParameter echo must not cancel the live scratch gate. */
static void expect_host_echo(vs_instance *s,int i,float v){
    int k=echo_slot(i);if(k<0)return;
    atomic_store_explicit(&s->expected_pattern_echo_until[k],mono_ms()+350ULL,memory_order_relaxed);
    atomic_store_explicit(&s->expected_pattern_echo[k],1+(int)lrintf(clamp01(v)*100000.f),memory_order_release);
}
static int consume_host_echo(vs_instance *s,int i,float v){
    int k=echo_slot(i);if(k<0)return 0;
    int expected=atomic_load_explicit(&s->expected_pattern_echo[k],memory_order_acquire);
    if(expected<1 || expected!=1+(int)lrintf(clamp01(v)*100000.f))return 0;
    if(mono_ms()>atomic_load_explicit(&s->expected_pattern_echo_until[k],memory_order_relaxed))return 0;
    return atomic_compare_exchange_strong_explicit(&s->expected_pattern_echo[k],&expected,0,memory_order_acq_rel,memory_order_relaxed);
}
static const vs_param *param(int32_t i){return i>=0&&i<VS_PARAM_COUNT?&VS_PARAMS[i]:NULL;}
static vs_instance *instance(AEffect *fx){return fx?(vs_instance*)fx->object:NULL;}
static void get_string_locked(vs_instance *s,const char*k,char*out,size_t n){
    if(!s||!k||!out||n<2)return;
    out[0]=0;
    if(!s->api->get_param(s->deck,k,out,(int)n))out[0]=0;
}
extern int vs_cut_release(void*,const unsigned char*);
extern int vs_fader_gated(const void*);
extern float vs_fader_display(const void*);
extern float vs_record_phase(const void *deck);
/* Address exact filmstrip frames regardless of host frame rounding. */
static int phase_frame(float phase){
    int frame=(int)lrintf(phase*VS_PLATTER_FRAMES);
    return frame>=VS_PLATTER_FRAMES?0:frame;
}
static float frame_value(int frame){return (float)frame/(VS_PLATTER_FRAMES-1);}
static DJMap *dj_active(vs_instance*s){return &s->dj[s->dj_slot];}
static float dj_value(vs_instance*s,int i){
    DJBinding*b=&dj_active(s)->b[DJ_JOG];
    switch(i){
    case DJP_PROFILE:return (float)s->dj_slot/(DJ_PROFILES-1);
    case DJP_TARGET:return (float)s->dj_target/(DJ_COUNT-1);
    case DJP_MODE:return (float)(b->enabled?dj_mode(b):b->mode)/(DJ_MODES-1);
    case DJP_SENSITIVITY:return clamp01((float)(b->scale-.125)/7.875f);
    case DJP_INVERT:return (float)b->invert;
    default:return 0.f;
    }
}
static void strip_sync_profile(vs_instance*s){
    uint16_t notes[128]={0};const DJMap*m=dj_active(s);
    for(int j=0;j<DJ_COUNT;j++){
        const DJBinding*b=&m->b[j];
        if(b->enabled && b->type==DJ_NOTE && b->channel>=1 && b->channel<=16 &&
           b->number>=0 && b->number<128)
            notes[b->number]|=(uint16_t)(1u<<(b->channel-1));
    }
    vs_strip_profile(s->deck,notes);
}
static void dj_status(vs_instance*s,const char*text){
    strip_sync_profile(s);
    snprintf(s->dj_status,sizeof s->dj_status,"%s",text);
    s->dj_revision++;
    s->refresh_pending=1;
    s->refresh_repeats=3;
}
static void dj_abort(vs_instance*s){
    vs_dj_release(s->deck,0);
    s->dj_touch=0;
    s->dj_deadline=0;
    dj_reset(dj_active(s));
}
static void dj_param(vs_instance*s,int i,float v){
    DJMap*m=dj_active(s);
    DJBinding*b=&m->b[DJ_JOG];
    int next=s->dj_slot;
    if(i==DJP_PROFILE)next=(int)lrintf(v*(DJ_PROFILES-1));
    if(i==DJP_PROFILE&&next!=s->dj_slot){
        dj_abort(s);s->dj_slot=next;dj_reset(dj_active(s));s->dj_learn=0;
        dj_status(s,"Profile selected");
    }else if(i==DJP_TARGET){
        next=(int)lrintf(v*(DJ_COUNT-1));
        if(next!=s->dj_target){s->dj_target=next;s->dj_learn=0;dj_status(s,"Control selected");}
    }else if(i==DJP_MODE){
        next=(int)lrintf(v*(DJ_MODES-1));
        if(b->enabled&&b->type==DJ_BEND&&next!=DJ_LINEAR)next=DJ_ABS;
        if(next!=b->mode){
            dj_abort(s);b->mode=next;dj_status(s,"Format changed");
        }
    }else if(i==DJP_SENSITIVITY){
        const double scale=.125+7.875*v;
        if(fabs(b->scale-scale)>.00001){b->scale=scale;dj_status(s,"Sensitivity changed");}
    }else if(i==DJP_INVERT){
        next=v>.5f;
        if(b->invert!=next){
            dj_abort(s);b->invert=next;dj_status(s,"Direction changed");
        }
    }else if(v>.5f && i>=DJP_LEARN&&i<=DJP_CANCEL){
        atomic_store_explicit(&s->pending_reset[i],1,memory_order_release);
        if(i==DJP_LEARN){
            s->api->set_param(s->deck,"dj5_strip_cancel","1");
            dj_abort(s);s->dj_learn=1;dj_status(s,"Move / press control");
        }else if(i==DJP_CLEAR){
            dj_abort(s);s->dj_learn=0;m->b[s->dj_target].enabled=0;
            dj_status(s,"Assignment cleared");
        }else if(i==DJP_CANCEL){
            s->dj_learn=0;dj_status(s,"Learn cancelled");
        }else{
            s->dj_learn=0;
            s->dj_writes[s->dj_slot]=*m;
            s->dj_pending|=1u<<s->dj_slot;
            dj_status(s,"Saving profile...");
        }
    }
}
static void dj_display(vs_instance*s,int i,char*out,size_t n){
    const DJBinding*b=&dj_active(s)->b[s->dj_target];
    if(i==DJP_STATUS)snprintf(out,n,"%s",s->dj_status);
    else if(i==DJP_BINDING){
        if(!b->enabled)snprintf(out,n,"Not assigned");
        else if(b->type==DJ_BEND)snprintf(out,n,"CH %d / Pitch bend",b->channel);
        else snprintf(out,n,"CH %d / %s %d",b->channel,b->type==DJ_CC?"CC":"Note",b->number);
    }else if(i==DJP_SENSITIVITY)snprintf(out,n,"%.2fx",dj_active(s)->b[DJ_JOG].scale);
    else if(VS_PARAMS[i].nchoices){
        int idx=(int)lrintf(dj_value(s,i)*(VS_PARAMS[i].nchoices-1));
        snprintf(out,n,"%s",VS_PARAMS[i].choices[idx]);
    }else out[0]=0;
}
static float engine_value_locked(vs_instance *s,int32_t i){
    const vs_param *p=param(i);if(!p)return 0.f;
    if(i>=DJP_PROFILE&&i<=DJP_BINDING)return dj_value(s,i);
    if(i>=VS_AUTO_FIRST&&i<VS_AUTO_FIRST+VS_AUTO_COUNT)return s->auto_lane[i-VS_AUTO_FIRST];
    if(i>=FILE_LIGHT)return atomic_load(&s->lit_row)==i-FILE_LIGHT+1?1.f:0.f;
    if(i>=OVERVIEW_BASE)return atomic_load(&s->overview[i-OVERVIEW_BASE]);
    if(i==247)return vs_fader_display(s->deck);
    if(i==46)return frame_value(phase_frame(vs_record_phase(s->deck)));
    if(p->momentary)return 0.f;
    if(p->is_text){
        if(!strncmp(p->key,"browse_row",10)){
            char k[64],v[32];snprintf(k,sizeof(k),"%s_on",p->key);get_string_locked(s,k,v,sizeof(v));
            return atof(v)>.5?1.f:0.f;
        }
        return 0.f;
    }
    char buf[128];get_string_locked(s,p->key,buf,sizeof(buf));
    if(!buf[0])return clamp01((p->defval-p->minval)/(p->maxval-p->minval ? p->maxval-p->minval:1));
    if(p->nchoices){
        for(int j=0;j<p->nchoices;j++)if(!strcmp(buf,p->choices[j]))return p->nchoices==1?0.f:(float)j/(p->nchoices-1);
        /* Some engine enum readouts use numeric labels. */
        return 0.f;
    }
    float denom=p->maxval-p->minval;
    return denom>0?clamp01(((float)atof(buf)-p->minval)/denom):0.f;
}
static void capture_command(vs_instance*s,int cc,int armed_cue){
    uint8_t message[]={(uint8_t)cc,armed_cue?126:127};
    if(cc==VS_CC_PLAY||cc==VS_CC_STOP){
        message[0]=VS_CC_MOTOR;
        message[1]=cc==VS_CC_PLAY?VS_MOTOR_PLAY:VS_MOTOR_STOP;
    }
    (void)vs_midi_out(&s->midi_out,message,1);
}
/* Bipolar, with both endpoints and neutral represented exactly. The
   engine limits motor speed to the selected range after applying pitch. */
static unsigned pitch_code(float percent){
    return (unsigned)(8192+lrintf(percent*(percent<0.f?512.f:8191.f/16.f)));
}
static float pitch_percent(unsigned code){
    return ((int)code-8192)*(code<8192?1.f/512.f:16.f/8191.f);
}
static void flush_pitch_locked(vs_instance*s){
    if(s->pitch_pending&&vs_midi_out(&s->midi_out,s->pitch_out,s->pitch_pending))
        s->pitch_pending=0;
}
/* The producer lock makes a coarse/fine pair one queue transaction.
   Retry the last position if the output queue was full. A later RESET
   supersedes an unsent position, including within one audio callback. */
static void queue_pitch_locked(vs_instance*s,const uint8_t *data,unsigned n){
    if(atomic_load_explicit(&s->midi_out.ready,memory_order_acquire)!=1)return;
    memcpy(s->pitch_out,data,2*n);
    s->pitch_pending=n;
    flush_pitch_locked(s);
}
static void set_pitch_locked(vs_instance*s,float v,int capture){
    const unsigned prior=pitch_code(vs_deck_pitch(s->deck));
    const vs_param *p=param(4);
    vs_deck_set_pitch(s->deck,p->minval+v*(p->maxval-p->minval));
    s->values[4]=v;
    const unsigned code=pitch_code(vs_deck_pitch(s->deck));
    if(capture&&code!=prior){
        const uint8_t pair[]={VS_CC_PITCH_HI,(uint8_t)(code>>7),
                              VS_CC_PITCH_LO,(uint8_t)(code&127)};
        queue_pitch_locked(s,pair,2);
    }
}
static uint8_t fader_cc(float v){return (uint8_t)lrintf(clamp01(v)*127.f);}

static void touch_fader_locked(vs_instance*s,float value){
    VSScratchState before;
    vs_auto_state(s->deck,&before);
    vs_dj_fader(s->deck,value);
    s->values[7]=value;
    if(atomic_load_explicit(&s->midi_out.ready,memory_order_acquire)!=1)return;
    /* Always move the audio fader at full precision. A repeated MIDI value
       needs no new event. Preserve fast cuts even within one host block. */
    if(fader_cc((float)before.fader)==fader_cc(value)){
        if(s->touch_fader_pending)s->touch_fader_value=value;
        return;
    }
    if(s->touch_fader_pending){
        const uint8_t cc[]={VS_CC_FADER,fader_cc(s->touch_fader_value)};
        (void)vs_midi_out(&s->midi_out,cc,1);
    }
    s->touch_fader_value=value;
    s->touch_fader_pending=1;
}
static void apply_control_locked(vs_instance*s,int i,float v,char *b,double stamp){
    if(i==4){set_pitch_locked(s,v,1);return;}
    if(i==7){touch_fader_locked(s,v);return;}
    const vs_param *p=param(i);
    if((i==48||i==49) && s->raw.route.status &&
       vs_rt_host(&s->raw.route,i-48,v,stamp,vs_raw_platter,s->deck)){
        return;
    }
    /* Normalize fallback Y to the same upright screen convention as evdev.
     * Keep the original host value intact for the raw mapping handshake. */
    if(i==49 && (s->raw.route.invert_host_y==1 ||
       (s->raw.route.invert_host_y<0&&s->raw.route.learned_y==2)))
        snprintf(b,48,"%.5f",1.f-v);
    /* The MPC host can echo our audioMasterAutomate readout updates back
     * through setParameter(). The old code interpreted even the SAME value
     * as a fresh technique-selection command, restarting the active technique from the cue and
     * making responsive pattern pads sound dead after one gesture.
     * Pattern selection is idempotent: do not mutate a running one-shot or phase
     * when the requested pattern is already the engine's current pattern. */
    if(consume_host_echo(s,i,v) ||
       ((i==1 || i==97) && fabsf(v-engine_value_locked(s,i))<.0001f &&
        !(i==1 && v<.0001f && engine_value_locked(s,97)>.55f))){
        s->values[i]=v;
        return;
    }
    int pat_tap=-1;
    if(!strncmp(p->key,"pattern_tap",11)){
        char *end=NULL;
        long k=strtol(p->key+11,&end,10);
        if(end && !*end && k>=0 && k<=87) pat_tap=(int)k;
    }
    if(i>=DJ_HIT0&&i<=DJ_HIT15)pat_tap=five_fav(s->deck,i-DJ_HIT0);
    const int cue_index=(i>=85&&i<=88)?i-85:(i>=182&&i<=185)?i-182+4:-1;
    const int armed_cue=cue_index>=0&&v>.5f&&engine_value_locked(s,84)>.5f;
    int rpm_changed=i==3&&fabsf(v-engine_value_locked(s,3))>.001f;
    if(i==DJ_STRIP_LEARN && v>.5f && s->dj_learn){
        s->dj_learn=0;dj_status(s,"Learn cancelled");
    }
    s->api->set_param(s->deck,p->key,b);
    int cc=-1;
    if(v>.5f){
        if(i==36)cc=VS_CC_PLAY;
        if(i==37)cc=VS_CC_STOP;
        if(i==11)cc=VS_CC_CUE;
        if(cue_index>=0)cc=cue_index<4?VS_CC_HOT1+cue_index:VS_CC_HOT5+cue_index-4;
    }
    if(cc>=0)capture_command(s,cc,armed_cue);
    /* One command per tap, even in touch-only banks. Alternate bit 6
       so repeated hits remain distinct for MIDI recorders. */
    int command=(pat_tap>=0&&v>.5f)?pat_tap+1:0;
    if(i==83&&s->screen_hold!=(v>.5f)){
        s->screen_hold=v>.5f;command=s->screen_hold?57:58;
    }
    if(i==82&&v>.5f)command=59;
    if(i==30&&v>.5f){
        const uint8_t reset[]={118,(uint8_t)(60+s->tap_phase)};
        if(atomic_load_explicit(&s->midi_out.ready,memory_order_acquire)==1){
            queue_pitch_locked(s,reset,1);
            s->tap_phase^=64;
        }
    }
    if(rpm_changed)command=61+(int)lrintf(v*2.f);
    if(v>.5f&&((pat_tap>=88&&pat_tap<=91)||i==DJ_PLAY_CUSTOM||i==DJ_EDIT_PLAY||i==DJ_HALT)){
        int code=pat_tap>=88?pat_tap-87:i==DJ_PLAY_CUSTOM?5:i==DJ_EDIT_PLAY?6:7;
        uint8_t msg[]={86,(uint8_t)(code+s->tap_phase)};
        if(vs_midi_out(&s->midi_out,msg,1))s->tap_phase^=64;
        command=0;
    }
    if(command){
        int ef=pat_tap>=56; if(ef)command=pat_tap-55;
        uint8_t msg[]={ef?85:118,(uint8_t)(command+s->tap_phase)};
        if(vs_midi_out(&s->midi_out,msg,1))s->tap_phase^=64;
    }
    if(i==139&&s->screen_cut!=(v>.5f)){
        s->screen_cut=v>.5f;
        uint8_t msg[]={119,s->screen_cut?127:0};
        vs_midi_out(&s->midi_out,msg,1);
    }
    if(i==37&&v>.5f){
        dj_abort(s);
        s->screen_cut=0;
        s->cap_frame=-1;
    }
    if(pat_tap>=0 && v>.5f && pat_tap<=7){
        float newpat=engine_value_locked(s,1);
        atomic_store_explicit(&s->pending_pattern,(int)lrintf(newpat*7.f),memory_order_release);
    }
    if(p->momentary && v>.5f){
        /* Follow Scratchivision's proven pattern: press, spring back, then
         * notify the MPC host on the next audio callback. A local reset alone
         * is insufficient to reset the host's cached UI control state. */
        s->api->set_param(s->deck,p->key,p->nchoices?p->choices[0]:"0");
        s->values[i]=0.f;
        atomic_store_explicit(&s->pending_reset[i],1,memory_order_release);
        if(!strcmp(p->key,"deck_play")) atomic_store_explicit(&s->pending_motor,1,memory_order_release);
        if(!strcmp(p->key,"deck_stop")) atomic_store_explicit(&s->pending_motor,0,memory_order_release);
    }else s->values[i]=v;
    /* Avoid rebuilding the entire GUI after each high-frequency scratch,
     * crossfade or waveform drag. Only commands that change text/status
     * require an extra display refresh. */
    if((p->momentary && v>.5f && pat_tap<0 && strcmp(p->key,"reset") &&
        strcmp(p->key,"deck_play") && strcmp(p->key,"deck_stop")) ||
       !strcmp(p->key,"browse_source") ||
       !strcmp(p->key,"slot") || !strcmp(p->key,"bank_number")){
        s->refresh_pending=1;
        s->refresh_repeats=3;
    }
}

/* One consumer under the deck mutex. Concurrent producers and overflow
 * fall back to the usual mutex path. Never wait on a producer in render. */
static int enqueue_control(vs_instance*s,int i,float v,const char*b,double stamp,const VSRawPoint*raw){
    if(atomic_exchange_explicit(&s->writing,1,memory_order_acquire))return 0;
    unsigned w=atomic_load_explicit(&s->write_pos,memory_order_relaxed);
    int room=w-atomic_load_explicit(&s->read_pos,memory_order_acquire)<64u;
    if(room){
        unsigned k=w%64u;
        s->controls[k].i=i;
        s->controls[k].v=v;
        s->controls[k].stamp=stamp;
        if(raw)s->controls[k].raw=*raw;
        else strcpy(s->controls[k].value,b);
        atomic_store_explicit(&s->write_pos,w+1,memory_order_release);
    }
    atomic_store_explicit(&s->writing,0,memory_order_release);
    return room;
}
static void drain_controls(vs_instance*s){
    unsigned r=atomic_load_explicit(&s->read_pos,memory_order_relaxed);
    unsigned end=atomic_load_explicit(&s->write_pos,memory_order_acquire);
    while(r!=end){
        unsigned k=r%64u;
        if(s->controls[k].i<0)
            vs_rt_point(&s->raw.route,&s->controls[k].raw,s->controls[k].stamp,vs_raw_platter,s->deck);
        else apply_control_locked(s,s->controls[k].i,s->controls[k].v,
                             s->controls[k].value,s->controls[k].stamp);
        atomic_store_explicit(&s->read_pos,++r,memory_order_release);
    }
}
/* Keep raw positions and host XY confirmations in one ordered queue.
 * Ownership and cancellation still run under the deck lock. */
static void raw_input(void *arg,const VSRawPoint *p){
    vs_instance*s=arg;
    double now=vs_rt_now();
    int queued=atomic_load_explicit(&s->rendering,memory_order_acquire)&&
        enqueue_control(s,-1,0,NULL,now,p);
    if(queued&&atomic_load_explicit(&s->rendering,memory_order_acquire))return;
    pthread_mutex_lock(&s->lock);
    drain_controls(s);
    if(!queued)vs_rt_point(&s->raw.route,p,now,vs_raw_platter,s->deck);
    pthread_mutex_unlock(&s->lock);
}
static void set_float(AEffect *fx,int32_t i,float v){
    if(i>=162&&i<=170)return;
    vs_instance *s=instance(fx);const vs_param *p=param(i);if(!s||!p)return;
    if(i>=18&&i<=23&&auto_notify==s)return; /* echoed file highlight */
    if(i>=OVERVIEW_BASE||i==247||!isfinite(v))return;
    if(i>=DJ_SYNC&&(auto_notify==s||p->is_text||(i>=DJ_PEAK0&&i<=DJ_CUE_NO)||(i>=DJ_PAINT0&&i<=DJ_PAINT7)))return;
    v=clamp01(v);
    if(i>=DJP_PROFILE&&i<=DJP_BINDING){
        if(auto_notify==s)return;
        pthread_mutex_lock(&s->lock);dj_param(s,i,v);pthread_mutex_unlock(&s->lock);return;
    }
    if((i==2||i==4||i==7)&&auto_notify==s)return;
    if(i>=VS_AUTO_FIRST&&i<VS_AUTO_FIRST+VS_AUTO_COUNT){
        if(auto_notify==s)return;
        const int k=i-VS_AUTO_FIRST;
        pthread_mutex_lock(&s->lock);
        if(!s->auto_writing && (s->auto_frames>=s->auto_echo_until[k] ||
           fabsf(s->auto_echo[k]-v)>.00001f)){
            s->auto_lane[k]=v;
            s->auto_dirty|=VS_AUTO_BIT(k);
        }
        pthread_mutex_unlock(&s->lock);
        return;
    }
    /* These are genuine read-only outputs for the native waveform/spinning
     * display. A host automation echo must never be interpreted as a scratch. */
    if(!strcmp(p->key,"spin_phase")||!strncmp(p->key,"wave_bin_",9)||!strcmp(p->key,"cue_info"))return;
    char b[48];
    if(p->is_text){
        /* Browser row buttons are text readouts that can be tapped. */
        if(!strncmp(p->key,"browse_row",10)){
            pthread_mutex_lock(&s->lock);
            s->api->set_param(s->deck,p->key,v>.5?"1":"0");
            s->refresh_pending=1;
            s->refresh_repeats=3;
            pthread_mutex_unlock(&s->lock);
        }
        return;
    }
    if(p->nchoices){
        int k=(int)lrintf(v*(p->nchoices-1));if(k<0)k=0;if(k>=p->nchoices)k=p->nchoices-1;
        snprintf(b,sizeof(b),"%s",p->choices[k]);
    }else{
        float number=p->minval+v*(p->maxval-p->minval);
        if(p->integer)snprintf(b,sizeof(b),"%.0f",number);
        else snprintf(b,sizeof(b),"%.5f",number);
    }
    int live=(i>=DJ_HIT0&&i<=DJ_HIT15)||(i>=DJ_PUNCH1&&i<=DJ_PUNCH8)||i==48||i==49||i==139||i==4||i==30||i==7||i==11||i==36||i==37||
             (i>=82&&i<=88)||(i>=182&&i<=185)||!strncmp(p->key,"pattern_tap",11);
    double stamp=(i==48||i==49)?vs_rt_now():0.;
    if(live && atomic_load_explicit(&s->rendering,memory_order_acquire) &&
       enqueue_control(s,i,v,b,stamp,NULL)){
        /* The callback may have ended while we published the event. */
        if(atomic_load_explicit(&s->rendering,memory_order_acquire))return;
        pthread_mutex_lock(&s->lock);
        drain_controls(s);
        pthread_mutex_unlock(&s->lock);
        return;
    }
    pthread_mutex_lock(&s->lock);
    drain_controls(s);
    apply_control_locked(s,i,v,b,stamp);
    pthread_mutex_unlock(&s->lock);
}
static float get_float(AEffect *fx,int32_t i){
    if(i>=162&&i<=170)return 0.f;
    vs_instance *s=instance(fx);if(!s||!param(i))return 0.f;
    if(i>=FILE_LIGHT)return atomic_load(&s->lit_row)==i-FILE_LIGHT+1?1.f:0.f;
    if(i>=OVERVIEW_BASE)return atomic_load_explicit(&s->overview[i-OVERVIEW_BASE],memory_order_acquire);
    pthread_mutex_lock(&s->lock);
    float v=engine_value_locked(s,i);
    pthread_mutex_unlock(&s->lock);
    return v;
}
void vs_set_output_rate(void*,double);
void vs_render_float(void*,float*,int);
typedef struct { float values[VS_AUTO_COUNT]; unsigned mask; int begin,end; } VSAutoOut;
static float norm_speed(double r){return clamp01((float)(.5+r/12.));}
static void auto_emit(vs_instance*s,VSAutoOut*out,int k,float v){
    s->auto_lane[k]=s->auto_echo[k]=out->values[k]=v;
    s->auto_echo_until[k]=s->auto_frames+(uint64_t)s->sample_rate/12u;
    out->mask|=VS_AUTO_BIT(k);
}
/* The legacy host automation fallback snapshots all lanes. With Touch MIDI
 * the fader is event-driven, so scratching over a recorded fade never
 * prints CC110 from the playback or from an unchanged fader. */
static VSAutoOut read_live_for_sequencer(vs_instance*s,const VSScratchState*q,int snapshot_fader){
    VSAutoOut out={0};
    const float rate=norm_speed(q->rate),fader=clamp01((float)q->fader);
    const uint64_t frame=s->auto_frames;
    const unsigned cadence=(unsigned)s->sample_rate/60u;
    if(q->held){
        if(!s->auto_writing||q->grab!=s->auto_grab){
            out.begin=!s->auto_writing;
            s->auto_writing=1;
            s->auto_tail=0;
            s->auto_grab=q->grab;
            /* Cache the exact sample cursor at the grab, not the moving
             * cursor observed later at the end of this audio block. */
            auto_emit(s,&out,VS_AUTO_START,clamp01((float)q->start));
            auto_emit(s,&out,VS_AUTO_MOTOR,q->motor?1.f:0.f);
            auto_emit(s,&out,VS_AUTO_RATE,rate);
            auto_emit(s,&out,VS_AUTO_LIFT,.5f);
            if(snapshot_fader)auto_emit(s,&out,VS_AUTO_FADER,fader);
            auto_emit(s,&out,VS_AUTO_GRAB,1.f);
            s->auto_rate_at=s->auto_fader_at=frame;
        }else{
            if(s->auto_lane[VS_AUTO_MOTOR]!=(q->motor?1.f:0.f))
                auto_emit(s,&out,VS_AUTO_MOTOR,q->motor?1.f:0.f);
            const float old=s->auto_lane[VS_AUTO_RATE];
            const int edge=(rate==.5f && old!=.5f)||((rate-.5f)*(old-.5f)<0.f);
            const uint64_t dt=frame-s->auto_rate_at;
            if((dt>=cadence&&fabsf(rate-old)>.0008f)||
               (edge&&dt>=cadence/2u&&fabsf(rate-old)>.0004f)){
                auto_emit(s,&out,VS_AUTO_RATE,rate);
                s->auto_rate_at=frame;
            }
            const float previous=s->auto_lane[VS_AUTO_FADER];
            const int cut=(fader<=.01f)!=(previous<=.01f)||(fader>=.99f)!=(previous>=.99f);
            if(snapshot_fader&&fabsf(fader-previous)>.001f&&(frame-s->auto_fader_at>=cadence||cut)){
                auto_emit(s,&out,VS_AUTO_FADER,fader);
                s->auto_fader_at=frame;
            }
        }
    }else if(s->auto_writing){
        s->auto_writing=0;
        s->auto_tail=q->carry;
        out.end=1;
        auto_emit(s,&out,VS_AUTO_LIFT,norm_speed(q->lift));
        if(snapshot_fader&&fabsf(fader-s->auto_lane[VS_AUTO_FADER])>.001f)
            auto_emit(s,&out,VS_AUTO_FADER,fader);
        auto_emit(s,&out,VS_AUTO_GRAB,0.f);
    }else if(s->auto_tail){
        s->auto_tail=q->carry;
        if(snapshot_fader&&fabsf(fader-s->auto_lane[VS_AUTO_FADER])>.001f &&
           (frame-s->auto_fader_at>=cadence||fader<=.01f||fader>=.99f)){
            auto_emit(s,&out,VS_AUTO_FADER,fader);
            s->auto_fader_at=frame;
        }
    }
    return out;
}
static int send_motion(vs_instance*s,const VSAutoOut*out){
    if(!out->mask)return 1;
    uint8_t data[22];unsigned n=0;
    static const unsigned cc[]={VS_CC_START_HI,VS_CC_MOTOR,VS_CC_RATE_HI,
                                VS_CC_LIFT_HI,VS_CC_FADER,VS_CC_GRAB};
    for(int k=0;k<VS_AUTO_COUNT;k++)if(out->mask&VS_AUTO_BIT(k)){
        const float v=out->values[k];
        if(k==VS_AUTO_START||k==VS_AUTO_RATE||k==VS_AUTO_LIFT){
            const unsigned limit=k==VS_AUTO_START?16383u:16382u; /* exact signed zero */
            const unsigned q=(unsigned)lrintf(v*(float)limit);
            data[n++]=cc[k];data[n++]=(uint8_t)(q>>7);
            data[n++]=cc[k]+1;data[n++]=(uint8_t)(q&127);
        }else{
            data[n++]=cc[k];data[n++]=(uint8_t)lrintf(v*127.f);
        }
    }
    return vs_midi_out(&s->midi_out,data,n/2);
}
/* Do not feed sequencer playback back into the recording port. */
static int priority_release(vs_instance*s,const unsigned char*m){
    /* A pitch wheel returning to center must survive a full MIDI buffer. */
    if((m[0]&0xf0)==0xe0&&m[1]==0&&m[2]==64)return 1;
    return (m[0]==0xbf&&m[1]==VS_CC_GRAB&&m[2]<64)||vs_cut_release(s->deck,m);
}
static void replay_transport(vs_instance*s,int play){
    s->midi_lane[VS_AUTO_MOTOR]=play?1.f:0.f;
    s->api->set_param(s->deck,play?"deck_play":"deck_stop","On");
    if(!play){s->screen_cut=0;s->cap_frame=-1;s->midi_held=0;s->midi_start_parts=0;dj_abort(s);}
}
static int receive_motion(vs_instance*s,const unsigned char*m){
    const unsigned cc=m[1],v=m[2]&127u;
    if(m[0]!=0xbf)return 0;
    if(cc==VS_CC_PITCH_HI||cc==VS_CC_PITCH_LO){
        /* Accept either event order at the same sample offset and retain
           the other half if the sequencer removes redundant values.
           No platter state, cut, trigger or outgoing MIDI is involved. */
        if(cc==VS_CC_PITCH_HI)s->pitch_in=(v<<7)|(s->pitch_in&127u);
        else s->pitch_in=(s->pitch_in&~127u)|v;
        vs_deck_set_pitch(s->deck,pitch_percent(s->pitch_in));
        return 1;
    }
    if(cc==86){
        int code=v&63;
        if(code>=1&&code<=4)s->api->set_param(s->deck,"dj5_memory",(const char*[]){"0","1","2","3"}[code-1]);
        if(code>=1&&code<=7)s->api->set_param(s->deck,code==6?"dj5_edit_play":code==7?"dj5_halt":"dj5_play","1");
        return 1;
    }
    if(cc==85){unsigned code=v&63u;if(code>=1&&code<=32)s->api->set_param(s->deck,VS_PARAMS[288+code].key,"On");return 1;}
    if(cc==118){
        unsigned code=v&63u;
        if(code>=61)s->api->set_param(s->deck,"rpm",VS_PARAMS[3].choices[code-61]);
        else if(code==60)s->api->set_param(s->deck,"pitch_reset","On");
        else if(code==59)s->api->set_param(s->deck,"set_cue","On");
        else if(code>=57)s->api->set_param(s->deck,"hold_cue",code==57?"On":"Off");
        else if(code>=1){
            int id=code<=8?73+code:code<=14?102+code:code<=24?175+code:180+code;
            s->api->set_param(s->deck,VS_PARAMS[id].key,"On");
        }
        return 1;
    }
    if(cc==119){s->api->set_param(s->deck,"cut_pad",v>=64?"On":"Off");return 1;}
    if(cc>=VS_CC_HOT5&&cc<=VS_CC_HOT8){
        if(v>=64){static const char*const extra[]={"hot_cue5","hot_cue6","hot_cue7","hot_cue8"};
            s->api->set_param(s->deck,"hot_store",v==126?"On":"Off");
            s->api->set_param(s->deck,extra[cc-VS_CC_HOT5],"On");}
        return 1;
    }
    if(cc<VS_CC_START_HI||cc>VS_CC_HOT4)return 0;
    float *a=s->midi_lane;
    if(cc<=VS_CC_LIFT_LO){
        const unsigned k=(cc-VS_CC_START_HI)/2;
        const unsigned lane=k==0?VS_AUTO_START:k==1?VS_AUTO_RATE:VS_AUTO_LIFT;
        if((cc-VS_CC_START_HI)%2==0){
            s->midi_high[k]=v;
            if(k==0)s->midi_start_parts=1;
        }else{
            a[lane]=clamp01((float)(s->midi_high[k]*128+v)/(k==0?16383.f:16382.f));
            if(k==0&&s->midi_start_parts==1)s->midi_start_parts=2;
            if(k==1&&s->midi_held)vs_auto_apply(s->deck,a,VS_AUTO_BIT(VS_AUTO_RATE));
        }
    }else if(cc==VS_CC_GRAB){
        if(v>=64){
            if(s->midi_start_parts==2){
                if(s->midi_held){a[VS_AUTO_GRAB]=0.f;a[VS_AUTO_LIFT]=.5f;
                   vs_auto_apply(s->deck,a,VS_AUTO_BIT(VS_AUTO_GRAB));}
                /* New grabs leave the fader alone. Legacy CC110 snapshots
                   already set this same position before their grab. */
                VSScratchState now;
                vs_auto_state(s->deck,&now);
                a[VS_AUTO_FADER]=(float)now.fader;
                a[VS_AUTO_GRAB]=1.f;s->midi_held=1;
                vs_auto_apply(s->deck,a,VS_AUTO_BIT(VS_AUTO_GRAB));
            }
            s->midi_start_parts=0;
        }else{
            a[VS_AUTO_GRAB]=0.f;s->midi_held=0;s->midi_start_parts=0;
            vs_auto_apply(s->deck,a,VS_AUTO_BIT(VS_AUTO_GRAB));
        }
    }else if(cc==VS_CC_MOTOR){
        if(v==VS_MOTOR_PLAY||v==VS_MOTOR_STOP){
            replay_transport(s,v==VS_MOTOR_PLAY);
            return 1;
        }
        a[VS_AUTO_MOTOR]=v>=64?1.f:0.f;
        if(s->midi_held)vs_auto_apply(s->deck,a,VS_AUTO_BIT(VS_AUTO_MOTOR));
    }else if(cc==VS_CC_FADER){
        a[VS_AUTO_FADER]=(float)v/127.f;
        /* The live platter has priority over scratch replay only. A fader
           overdub still plays while the performer is holding the vinyl. */
        vs_dj_fader(s->deck,a[VS_AUTO_FADER]);
        if(!s->touch_fader_pending)s->auto_lane[VS_AUTO_FADER]=a[VS_AUTO_FADER];
    }else if(v>=64){
        if(cc==VS_CC_PLAY||cc==VS_CC_STOP){
            replay_transport(s,cc==VS_CC_PLAY);
            return 1;
        }
        if(cc>=VS_CC_HOT1)s->api->set_param(s->deck,"hot_store",v==126?"On":"Off");
        static const char*const commands[]={"reset",
            "hot_cue1","hot_cue2","hot_cue3","hot_cue4"};
        s->api->set_param(s->deck,commands[cc-VS_CC_CUE],"On");
    }
    return 1;
}
static int receive_dj(vs_instance*s,const unsigned char*m,uint64_t frame){
    DJMap*map=dj_active(s);
    if(s->dj_learn){
        DJMessage q;
        if(dj_message(m,&q)){
            int a=s->dj_target;
            if(!dj_kind_allowed(a,q.type)||(q.channel==16&&a!=DJ_FADER))return 0;
            if(a!=DJ_JOG&&a!=DJ_FADER&&!dj_down(&q)){
                /* Do not mistake a release for the learning gesture, or
                 * swallow a release from a different note already sounding. */
                return 0;
            }
            int bound=dj_bind(map,a,&q);
            if(bound==1){
                if(a==DJ_JOG&&q.type==DJ_BEND&&map->b[a].mode!=DJ_LINEAR)
                    map->b[a].mode=DJ_ABS;
                s->dj_learn=0;dj_status(s,"Assigned / save profile");
            }else if(!bound)dj_status(s,"Already assigned");
            return 1; /* learning is not a performance trigger */
        }
    }
    int action;double v;
    if(!dj_decode(map,m,&action,&v))return 0;
    if(action>=DJ_FX_FIRST){
        int a=action-DJ_FX_FIRST+1;
        s->api->set_param(s->deck,"dj5_fx",v>0?(const char*[]){"0","1","2","3","4","5","6","7","8"}[a]:"0");
    }else if(action==DJ_TOUCH){
        int down=v>0.;
        if(down!=s->dj_touch){
            s->dj_touch=down;s->dj_deadline=0;
            if(down)vs_dj_grab(s->deck);else vs_dj_release(s->deck,1);
        }
    }else if(action==DJ_JOG){
        if(v!=0.&&(!map->b[DJ_TOUCH].enabled||s->dj_touch)&&vs_dj_grab(s->deck)){
            vs_dj_delta(s->deck,v);
            if(!map->b[DJ_TOUCH].enabled)s->dj_deadline=frame+(uint64_t)(s->sample_rate*.048);
        }
    }else if(action==DJ_FADER){
        vs_dj_fader(s->deck,v);s->dj_fader_dirty=1;
    }else if(v>0.){
        static const char*const keys[]={"deck_play","deck_stop","hot_cue1","hot_cue2","hot_cue3","hot_cue4","reset","hot_cue5","hot_cue6","hot_cue7","hot_cue8"};
        static const int cc[]={VS_CC_PLAY,VS_CC_STOP,VS_CC_HOT1,VS_CC_HOT2,VS_CC_HOT3,VS_CC_HOT4,VS_CC_CUE,VS_CC_HOT5,VS_CC_HOT6,VS_CC_HOT7,VS_CC_HOT8};
        const int k=action-DJ_PLAY;
        int armed=((action>=DJ_CUE1&&action<=DJ_CUE4)||(action>=DJ_CUE5&&action<=DJ_CUE8))&&engine_value_locked(s,84)>.5f;
        if(action==DJ_STOP){
            s->screen_cut=0;s->cap_frame=-1;
            /* Must keep the Stop binding pressed until a real release. */
            vs_dj_release(s->deck,0);s->dj_touch=0;s->dj_deadline=0;
            map->b[DJ_JOG].previous=-1;
        }
        s->api->set_param(s->deck,keys[k],"On");
        capture_command(s,cc[k],armed);
        if(action==DJ_PLAY||action==DJ_STOP)
            atomic_store_explicit(&s->pending_motor,action==DJ_PLAY,memory_order_release);
    }
    return 1;
}
static void render(AEffect *fx,float **input,float **output,int32_t frames){
    (void)input;
    vs_instance *s=instance(fx);if(!output||!output[0]||!output[1]||frames<=0)return;
    if(!s){for(int32_t i=0;i<frames;i++)output[0][i]=output[1][i]=0;return;}
    /* audioMasterGetTime: request PPQ and tempo before acquiring our lock.
       Transport flags describe edges, never a command to retrigger each block. */
    intptr_t addr=s->master?s->master(fx,7,0,0x600,NULL,0):0;
    ClockInfo ti={0};int known=addr>65535&&!(addr&3);
    if(known)memcpy(&ti,(void*)addr,sizeof ti);
    float block[256];int32_t pos=0;
    pthread_mutex_lock(&s->lock);
    int edge_play=five_transport(s->deck,known,(ti.flags&2)!=0,(ti.flags&1024)?ti.tempo:0,ti.flags&512,ti.ppq);
    if(edge_play>=0){atomic_store(&s->pending_motor,edge_play);if(!edge_play){dj_abort(s);s->screen_cut=0;}}
    atomic_store_explicit(&s->rendering,1,memory_order_release);
    drain_controls(s);
    if(s->raw.route.lift_at)
        vs_rt_flush(&s->raw.route,vs_rt_now(),vs_raw_platter,s->deck);
    if(s->auto_dirty){
        vs_auto_apply(s->deck,s->auto_lane,s->auto_dirty);
        s->auto_dirty=0;
    }
    int event_index=0;
    while(pos<frames){
        drain_controls(s);
        /* Replayed CC and pad events take effect at their host deltaFrames,
         * instead of at the start of the whole process block. */
        while(event_index<s->event_count && s->events[event_index].offset<=pos){
            const unsigned char*m=s->events[event_index++].data;
            if(!known&&(m[0]==0xfa||m[0]==0xfb||m[0]==0xfc)){
                int go=five_transport(s->deck,1,m[0]!=0xfc,0,0,0);
                if(go>=0){atomic_store(&s->pending_motor,go);if(!go){dj_abort(s);s->screen_cut=0;}}
                continue;
            }
            if(!receive_motion(s,m)&&(s->dj_learn||!vs_strip_note(s->deck,m))&&!receive_dj(s,m,s->auto_frames+pos))s->api->midi(s->deck,m,3);
        }
        uint64_t now=s->auto_frames+(uint64_t)pos;
        if(s->dj_deadline&&now>=s->dj_deadline){vs_dj_release(s->deck,1);s->dj_deadline=0;}
        int take=frames-pos>VS_LIVE_FRAMES?VS_LIVE_FRAMES:frames-pos;
        if(s->dj_deadline&&s->dj_deadline-now<(uint64_t)take)take=(int)(s->dj_deadline-now);
        if(event_index<s->event_count){
            int delta=s->events[event_index].offset-pos;
            if(delta>0&&delta<take)take=delta;
        }
        vs_render_float(s->deck,block,take);
        for(int j=0;j<take;j++){
            output[0][pos+j]=block[2*j];
            output[1][pos+j]=block[2*j+1];
        }
        pos+=take;
    }
    atomic_store_explicit(&s->rendering,0,memory_order_release);
    drain_controls(s);
    /* Events beyond this buffer are preserved for the next call. */
    int kept=0;
    for(int i=event_index;i<s->event_count;i++){
        vs_midi_event ev=s->events[i];ev.offset-=frames;
        if(ev.offset<0)ev.offset=0;
        s->events[kept++]=ev;
    }
    s->event_count=kept;
    /* Send infrequent host redraw requests after control changes so value
     * labels and asynchronous browser status have a chance to update. */
    if(s->refresh_frames<11025)s->refresh_frames+=frames;
    int ask=0;
    if(s->refresh_pending && s->refresh_frames>=11025){
        s->refresh_frames=0;
        ask=1;
        if(s->refresh_repeats>0)s->refresh_repeats--;
        if(s->refresh_repeats==0)s->refresh_pending=0;
    }
    /* Publish the latest hand/transport phase on the audio clock. Publish updates
     * on the same callback path as working MPC button acknowledgements,
     * not from a thread that the host may ignore. No call under our lock. */
    const int cap=(int)lrintf(100.f*clamp01(vs_fader_display(s->deck)));
    /* Coalesce intermediate cap positions only. The audio gain and
       incoming controls are still processed at the live slice rate.
       A change of gate is shown immediately, including A13 release. */
    const int interval=((s->sample_rate>0?s->sample_rate:44100)+59)/60;
    s->cap_elapsed=frames>=interval-s->cap_elapsed?interval:s->cap_elapsed+frames;
    const int gated=vs_fader_gated(s->deck);
    const int edge=gated!=s->cap_gated;
    s->cap_gated=gated;
    const int cap_changed=cap!=s->cap_frame&&
        (s->cap_frame<0||edge||s->cap_elapsed>=interval);
    if(cap_changed){s->cap_frame=cap;s->cap_elapsed=0;}
    const int frame=phase_frame(vs_record_phase(s->deck));
    const int pace=s->sample_rate>0?s->sample_rate:44100;
    const int elapsed=s->spin_elapsed;
    s->spin_elapsed=frames<pace-elapsed?elapsed+frames:pace;
    int publish=-1, kick=0;
    if(frame!=s->spin_frame &&
       (s->spin_frame<0 || s->spin_elapsed>=pace/60)){
        publish=frame;
        kick=s->spin_frame>=0 && elapsed>=pace/5;
        s->spin_frame=frame;
        s->spin_elapsed=0;
    }
    s->auto_frames+=(uint64_t)frames;
    VSScratchState scratch;
    vs_auto_state(s->deck,&scratch);
    const int midi_ready=atomic_load(&s->midi_out.ready)==1;
    VSAutoOut write=read_live_for_sequencer(s,&scratch,!midi_ready);
    float dj_fader=-1.f;
    if(s->dj_fader_dirty){
        float fader=clamp01((float)scratch.fader);
        int cut=(fader<=.01f)!=(s->auto_lane[VS_AUTO_FADER]<=.01f)||
                (fader>=.99f)!=(s->auto_lane[VS_AUTO_FADER]>=.99f);
        if((write.mask&VS_AUTO_BIT(VS_AUTO_FADER))||cut||
           s->auto_frames-s->auto_fader_at>=(uint64_t)s->sample_rate/60u){
            if(!(write.mask&VS_AUTO_BIT(VS_AUTO_FADER))&&fabsf(fader-s->auto_lane[VS_AUTO_FADER])>.001f)
                auto_emit(s,&write,VS_AUTO_FADER,fader);
            s->auto_fader_at=s->auto_frames;s->dj_fader_dirty=0;dj_fader=fader;
        }
    }
    if(midi_ready){
        /* Merge with the grab snapshot or lift, so a simultaneous move is
           present exactly once. The independent path never creates a grab.
           If the MIDI queue is full, retry the latest position next block. */
        if(s->touch_fader_pending){
            auto_emit(s,&write,VS_AUTO_FADER,s->touch_fader_value);
            s->auto_fader_at=s->auto_frames;
        }
        if(send_motion(s,&write))s->touch_fader_pending=0;
        flush_pitch_locked(s);
    }
    pthread_mutex_unlock(&s->lock);
    if(s->master){
        if(write.mask&&!midi_ready){
            /* Publish grab last, so seek/motor/speed are already known if
             * the host recognizes recording of external VST2 automation. */
            vs_instance *previous=auto_notify;auto_notify=s;
            if(write.begin)for(int k=0;k<VS_AUTO_COUNT;k++)
                s->master(fx,43,VS_AUTO_FIRST+k,0,NULL,0.f); /* audioMasterBeginEdit */
            for(int k=0;k<VS_AUTO_COUNT;k++)
                if(write.mask&VS_AUTO_BIT(k))
                    s->master(fx,0,VS_AUTO_FIRST+k,0,NULL,write.values[k]);
            if(write.end)for(int k=0;k<VS_AUTO_COUNT;k++)
                s->master(fx,44,VS_AUTO_FIRST+k,0,NULL,0.f); /* audioMasterEndEdit */
            auto_notify=previous;
        }
        /* Corresponds to SDK notifyHostParameterChanged() after resetting a
         * trigger. Never call into the MPC host with our audio mutex held. */
        for(int i=0;i<OVERVIEW_BASE;i++){
            if(atomic_load_explicit(&s->pending_reset[i],memory_order_relaxed) &&
               atomic_exchange_explicit(&s->pending_reset[i],0,memory_order_acq_rel))
                s->master(fx,0,i,0,NULL,0.f); /* audioMasterAutomate */
        }
        int motor=atomic_exchange_explicit(&s->pending_motor,-1,memory_order_acq_rel);
        if(motor>=0){
            /* Publish the persistent Motor parameter as an edit, independent
             * of the momentary buttons' spring-back acknowledgements. */
            vs_instance *previous=auto_notify;auto_notify=s;
            s->master(fx,43,2,0,NULL,0.f);
            s->master(fx,0,2,0,NULL,(float)motor);
            s->master(fx,44,2,0,NULL,0.f);
            auto_notify=previous;
        }
        int pat=atomic_exchange_explicit(&s->pending_pattern,-1,memory_order_acq_rel);
        if(pat>=0){float pv=(float)pat/7.f;expect_host_echo(s,1,pv);s->master(fx,0,1,0,NULL,pv);}
        if(dj_fader>=0.f){
            vs_instance*previous=auto_notify;auto_notify=s;
            s->master(fx,0,7,0,NULL,dj_fader);
            auto_notify=previous;
        }
        if(cap_changed)s->master(fx,0,247,0,NULL,cap*.01f);
        if(publish>=0)s->master(fx,0,46,0,NULL,frame_value(publish));
        if(ask||kick)s->master(fx,42,0,0,NULL,0.f);
    }
}
static void process(AEffect *fx,float **in,float **out,int32_t n){render(fx,in,out,n);}

/* Low-rate browser/status notifications, separate from audio-timed
 * platter publishing. Get a consistent snapshot, then release the lock
 * before calling the host. */
/* File IO runs after releasing the render mutex. */
extern int vs_map_pending(void*,char*,unsigned char*);
extern void vs_map_result(void*,int);
static void dj_flush(vs_instance*s){
    char path[4096];unsigned char notes[96];
    pthread_mutex_lock(&s->lock);
    int write_map=vs_map_pending(s->deck,path,notes);
    pthread_mutex_unlock(&s->lock);
    if(write_map){
        int ok=0;
        char tmp[4120];snprintf(tmp,sizeof tmp,"%s.XXXXXX",path);
        int fd=*path?mkstemp(tmp):-1;
        if(fd>=0){
            int full=write(fd,notes,96)==96;
            ok=close(fd)==0&&full&&rename(tmp,path)==0;
            if(!ok)unlink(tmp);
        }
        pthread_mutex_lock(&s->lock);vs_map_result(s->deck,ok);pthread_mutex_unlock(&s->lock);
    }
    for(int slot=0;slot<DJ_PROFILES;slot++){
        unsigned bit=1u<<slot;DJMap profile;
        pthread_mutex_lock(&s->lock);
        int pending=(s->dj_pending&bit)!=0;
        if(pending){s->dj_pending&=~bit;profile=s->dj_writes[slot];}
        pthread_mutex_unlock(&s->lock);
        if(!pending)continue;
        int saved=dj_save(&profile,s->dj_path[slot]);
        pthread_mutex_lock(&s->lock);
        if(s->dj_slot==slot&&!strcmp(s->dj_status,"Saving profile..."))
            dj_status(s,saved?"Profile saved":"Profile save failed");
        pthread_mutex_unlock(&s->lock);
    }
}
static void *vs_display_worker(void *arg){
    vs_instance *s=(vs_instance*)arg;
    float old_pattern=-1.f,old_hot_store=-1.f,old_extended=-1.f;
    unsigned old_revision=UINT32_MAX,old_browser_revision=UINT32_MAX;
    int old_raw=-1,selected_row=-1,confirm_row=0;
    unsigned old_five=~0u;
    float seen[VS_PARAM_COUNT]={0},overview[OVERVIEW_COLS];
    char old_cue_info[64]={0};unsigned old_midi_rev=UINT32_MAX;
    unsigned old_cut_rev=UINT32_MAX,old_dj_rev=UINT32_MAX;
    const struct timespec sleep_for={0,24000000};
    while(!atomic_load_explicit(&s->display_stop,memory_order_acquire)){
        nanosleep(&sleep_for,NULL);
        if(atomic_load_explicit(&s->display_stop,memory_order_acquire))break;
        float wave[24]={0};unsigned revision=0,browser_rev=0,midi_rev=0,cut_rev=0;
        float pattern=0.f,hot_store=0.f,extended=0.f;char cue_info[64]={0};
        pthread_mutex_lock(&s->lock);
        char b[64];
        get_string_locked(s,"waveform_revision",b,sizeof b);revision=(unsigned)strtoul(b,NULL,10);
        get_string_locked(s,"browse_revision",b,sizeof b);browser_rev=(unsigned)strtoul(b,NULL,10);
        int new_row=selected_row;
        if(browser_rev!=old_browser_revision){
            get_string_locked(s,"browse_visible_selection",b,sizeof b);
            new_row=atoi(b);
        }
        get_string_locked(s,"bank_a_revision",b,sizeof b);midi_rev=(unsigned)strtoul(b,NULL,10);
        get_string_locked(s,"midi_cut_revision",b,sizeof b);cut_rev=(unsigned)strtoul(b,NULL,10);
        get_string_locked(s,"cue_info",cue_info,sizeof cue_info);
        pattern=engine_value_locked(s,1);
        hot_store=engine_value_locked(s,84);
        extended=engine_value_locked(s,97);
        int raw_status=s->raw.route.status;
        /* Expose active grabs on query without redrawing the deck per touch. */
        if(raw_status==VS_RT_ACTIVE)raw_status=old_raw;
        int redraw=revision!=old_revision;
        if(redraw)vs_overview_copy(s->deck,overview);
        if(redraw)for(int i=0;i<24;i++){
            char key[32];snprintf(key,sizeof key,"wave_bin_%02d",i);
            get_string_locked(s,key,b,sizeof b);wave[i]=clamp01(strtof(b,NULL));
        }
        pthread_mutex_unlock(&s->lock);
        dj_flush(s);
        five_worker(s->deck,&s->lock);
        if(!s->master||!s->fx)continue;
        float next[VS_PARAM_COUNT];int todo[VS_PARAM_COUNT],count=0;
        pthread_mutex_lock(&s->lock);
        unsigned revision5=five_rev(s->deck);
        int full=revision5!=old_five||midi_rev!=old_midi_rev||redraw;
        int ids[]={DJ_CURSOR,DJ_FOLLOW,DJ_SYNC,DJ_SLIP,DJ_RATE,DJ_SWING,DJ_GRID,DJ_SPAN,DJ_CUE_NO,DJ_START,DJ_END,DJ_LEVEL,DJ_TUNE,DJ_REVERSE,DJ_MEMORY,DJ_FX,DJ_DEPTH,DJ_ATTACK,DJ_RELEASE,DJ_RETURN,DJ_COLOR,DJ_SPEED,DJ_ACCEL,DJ_GATE,DJ_LENGTH,8,9,118,DJ_SENSITIVITY,DJ_MOMENTUM,2,4,DJ_BEND_MODE,DJ_STRIP_MODE};
        for(size_t j=0;j<sizeof ids/sizeof *ids;j++){
            int i=ids[j];if(!full&&i!=DJ_CURSOR&&i!=4)continue;
            float u=engine_value_locked(s,i);
            /* If a conflicting request was refused, clear the cached host button too. */
            if(fabsf(u-seen[i])>(i==DJ_CURSOR?.002f:.0001f) ||
               (i==DJ_STRIP_MODE && s->values[i]!=u)){
                if(i==DJ_STRIP_MODE)s->values[i]=u;
                todo[count++]=i;seen[i]=next[i]=u;
            }
        }
        if(full)for(int i=DJ_PEAK0;i<=DJ_PUNCH8;i++){
            if(!((i>=DJ_PEAK0&&i<=DJ_LIT7)||(i>=DJ_PAINT0&&i<=DJ_PUNCH8)))continue;
            float u=engine_value_locked(s,i);
            if(fabsf(u-seen[i])>.0001f){todo[count++]=i;seen[i]=next[i]=u;}
        }
        old_five=revision5;
        pthread_mutex_unlock(&s->lock);
        vs_instance*notify_before=auto_notify;auto_notify=s;
        for(int j=0;j<count;j++){int i=todo[j];s->master(s->fx,0,i,0,NULL,next[i]);}
        /* Playhead motion already has a targeted parameter notification. */
        int refresh=full;
        for(int j=0;j<count;j++)if(todo[j]!=DJ_CURSOR)refresh=1;
        auto_notify=notify_before;
        unsigned dj_rev;
        float dj_values[DJP_BINDING-DJP_PROFILE+1];
        pthread_mutex_lock(&s->lock);
        dj_rev=s->dj_revision;
        if(dj_rev!=old_dj_rev)for(int i=DJP_PROFILE;i<=DJP_BINDING;i++)dj_values[i-DJP_PROFILE]=dj_value(s,i);
        pthread_mutex_unlock(&s->lock);
        if(dj_rev!=old_dj_rev){
            old_dj_rev=dj_rev;
            vs_instance*previous=auto_notify;auto_notify=s;
            for(int i=DJP_PROFILE;i<=DJP_INVERT;i++)
                if(!VS_PARAMS[i].momentary)s->master(s->fx,0,i,0,NULL,dj_values[i-DJP_PROFILE]);
            refresh=1;
            auto_notify=previous;
        }
        if(old_pattern<0.f||fabsf(old_pattern-pattern)>.0001f){
            old_pattern=pattern;expect_host_echo(s,1,pattern);s->master(s->fx,0,1,0,NULL,pattern);
        }
        if(old_extended<0.f||fabsf(old_extended-extended)>.0001f){
            old_extended=extended;expect_host_echo(s,97,extended);s->master(s->fx,0,97,0,NULL,extended);
        }
        if(old_hot_store<0.f||fabsf(old_hot_store-hot_store)>.0001f){
            old_hot_store=hot_store;s->master(s->fx,0,84,0,NULL,hot_store);
        }
        if(raw_status!=old_raw||browser_rev!=old_browser_revision||midi_rev!=old_midi_rev||
           cut_rev!=old_cut_rev||strcmp(cue_info,old_cue_info)){
            old_raw=raw_status;
            old_cut_rev=cut_rev;
            old_midi_rev=midi_rev;
            old_browser_revision=browser_rev;
            snprintf(old_cue_info,sizeof old_cue_info,"%s",cue_info);
            refresh=1;
        }
        if(redraw){
            int first=old_revision==UINT32_MAX;
            old_revision=revision;
            for(int i=0;i<OVERVIEW_COLS;i++)
                atomic_store_explicit(&s->overview[i],overview[i],memory_order_release);
            for(int i=0;i<OVERVIEW_COLS;i++){
                if(overview[i]==seen[OVERVIEW_BASE+i])continue;
                seen[OVERVIEW_BASE+i]=overview[i];
                s->master(s->fx,0,OVERVIEW_BASE+i,0,NULL,overview[i]);
            }
            for(int i=0;i<24;i++)if(first||seen[50+i]!=wave[i]){
                seen[50+i]=wave[i];
                s->master(s->fx,0,50+i,0,NULL,wave[i]);
            }
            refresh=1;
        }
        /* Independent read-only lights, after any waveform burst. One
         * deferred confirmation survives a simultaneous button release.
         * Supersede pending confirmation on another selection. */
        if(new_row!=selected_row || confirm_row){
            int changed=new_row!=selected_row;
            atomic_store(&s->lit_row,new_row);
            for(int row=1;row<=FILE_ROWS;row++){
                if(!changed || selected_row<0 || row==selected_row || row==new_row)
                    s->master(s->fx,0,FILE_LIGHT+row-1,0,NULL,row==new_row?1.f:0.f);
            }
            confirm_row=changed && selected_row>=0;
            selected_row=new_row;
        }
        if(refresh){
            vs_instance *prior=auto_notify;auto_notify=s;
            s->master(s->fx,42,0,0,NULL,0.f);
            auto_notify=prior;
        }

    }
    return NULL;
}

/* Stable state schema: only musical parameters, not browser gestures or
 * transient touch/momentary buttons. Indexes are locked by params.lock. */
static const int saved_controls[]={0,1,2,3,4,5,6,7,8,9,10,29,96,117,118};
#define VS_OLD_N_SAVED 13
#define VS_N_SAVED ((int)(sizeof(saved_controls)/sizeof(saved_controls[0])))
static size_t snapshot_bytes(unsigned version){return version>=11u?sizeof(vs_project_snapshot):version==10u?offsetof(vs_project_snapshot,mix):version==9u?offsetof(vs_project_snapshot,cue_paths):version==8u?offsetof(vs_project_snapshot,ef):version==7u?offsetof(vs_project_snapshot,extra):version==6u?offsetof(vs_project_snapshot,bank_b_note):offsetof(vs_project_snapshot,extra_cue_frames);}
static uint32_t chunk_checksum(const vs_project_snapshot *c){
    const unsigned char *p=(const unsigned char*)c;
    uint32_t x=2166136261u;
    for(size_t i=offsetof(vs_project_snapshot,bank);i<snapshot_bytes(c->version);i++){
        x^=p[i];x*=16777619u;
    }
    return x;
}
static int chunk_valid(const vs_project_snapshot *c){
    if(c->magic!=VS_SNAPSHOT_MAGIC || (c->version!=4u && c->version!=5u && c->version!=6u && c->version!=7u && c->version!=8u && c->version!=9u && c->version!=10u && c->version!=11u) ||
       c->bytes!=snapshot_bytes(c->version)||c->bank>16||c->checksum!=chunk_checksum(c))return 0;
    if(c->version>=5u && (c->reserved_midi[0]>1u ||
        (c->reserved_midi[0] && c->reserved_midi[1]>127u)))return 0;
    for(int i=0;i<VS_SLOTS;i++){
        if(!memchr(c->paths[i],0,VS_SOURCE_PATH_MAX))return 0;
        if(c->paths[i][0] && c->paths[i][0]!='/')return 0;
    }
    for(int i=0;i<VS_N_SAVED;i++){
        float v=c->controls[i];if(!isfinite(v)||v<0||v>1)return 0;
    }
    for(int i=0;i<VS_SLOTS;i++){
        if(c->cue_bits[i]&~(c->version>=6u?511u:31u))return 0;
        if(c->version>=6u)for(int j=0;j<4;j++)if(!isfinite(c->extra_cue_frames[i][j])||c->extra_cue_frames[i][j]<0||c->extra_cue_frames[i][j]>44100.0*45.0)return 0;
        for(int j=0;j<5;j++)if(!isfinite(c->cue_frames[i][j])||
              c->cue_frames[i][j]<0||c->cue_frames[i][j]>44100.0*45.0)return 0;
    }
    if(c->version>=8u)for(int b=0;b<2;b++){
        if(c->enabled[b]>1)return 0;
        if(c->enabled[b])for(int i=0;i<16;i++)
            if(c->extra[b][i]>127||memchr(c->extra[b],c->extra[b][i],i))return 0;
    }
    if(c->version>=11u&&!mix_valid(&c->mix))return 0;
    if(c->version>=10u){
        if(c->bypass>1)return 0;
        for(int i=0;i<8;i++){
            if(!memchr(c->cue_paths[i],0,VS_SOURCE_PATH_MAX)||(c->cue_paths[i][0]&&c->cue_paths[i][0]!='/')||c->linked_bits[i]>3)return 0;
            for(int j=0;j<2;j++){
                double v=c->linked_marks[i][j];if(!isfinite(v)||v<0||v>44100.*45)return 0;
            }
        }
    }
    if(c->version>=9u)for(int b=0;b<2;b++){
        if(c->ef_enabled[b]>1)return 0;
        if(c->ef_enabled[b])for(int i=0;i<16;i++)
            if(c->ef[b][i]>127||memchr(c->ef[b],c->ef[b][i],i))return 0;
    }
    if(c->version>=7u){
        if(c->bank_b_custom>1u)return 0;
        for(int i=0;i<16;i++)
            if(c->bank_b_note[i]>127||memchr(c->bank_b_note,c->bank_b_note[i],i))return 0;
    }
    if(c->bank_a_custom>1u)return 0;
    if(c->bank_a_custom){
        uint8_t used[128]={0};
        for(int i=0;i<16;i++){
            if(c->bank_a_note[i]>127 || used[c->bank_a_note[i]])return 0;
            used[c->bank_a_note[i]]=1;
        }
    }
    return 1;
}
static int chunk_valid_v3(const vs_project_snapshot_v3*c){
    if(c->magic!=VS_SNAPSHOT_MAGIC || (c->version!=2u&&c->version!=3u) ||
       c->bytes!=sizeof(*c)||c->bank>16)return 0;
    const unsigned char*p=(const unsigned char*)c;uint32_t x=2166136261u;
    for(size_t i=offsetof(vs_project_snapshot_v3,bank);i<sizeof(*c);i++){
        x^=p[i];x*=16777619u;
    }
    if(x!=c->checksum)return 0;
    for(int i=0;i<VS_SLOTS;i++){
        if(!memchr(c->paths[i],0,VS_SOURCE_PATH_MAX))return 0;
        if(c->paths[i][0]&&c->paths[i][0]!='/')return 0;
        if(c->cue_bits[i]&~31u)return 0;
        for(int j=0;j<5;j++)if(!isfinite(c->cue_frames[i][j])||
              c->cue_frames[i][j]<0||c->cue_frames[i][j]>44100.0*45.0)return 0;
    }
    for(int i=0;i<(c->version==2u?VS_OLD_N_SAVED:VS_N_SAVED);i++){
        if(!isfinite(c->controls[i])||c->controls[i]<0||c->controls[i]>1)return 0;
    }
    return 1;
}
static int chunk_valid_v1(const vs_project_snapshot_v1*c){
    if(c->magic!=VS_SNAPSHOT_MAGIC||c->version!=1u||
       c->bytes!=sizeof(*c)||c->bank>16)return 0;
    const unsigned char*p=(const unsigned char*)c;uint32_t x=2166136261u;
    for(size_t i=offsetof(vs_project_snapshot_v1,bank);i<sizeof(*c);i++){
        x^=p[i];x*=16777619u;
    }
    if(x!=c->checksum)return 0;
    for(int i=0;i<VS_SLOTS;i++){
        if(!memchr(c->paths[i],0,VS_SOURCE_PATH_MAX))return 0;
        if(c->paths[i][0]&&c->paths[i][0]!='/')return 0;
    }
    for(int i=0;i<VS_OLD_N_SAVED;i++)if(!isfinite(c->controls[i])||
         c->controls[i]<0||c->controls[i]>1)return 0;
    return 1;
}
static intptr_t dispatch(AEffect*fx,int32_t opcode,int32_t index,intptr_t value,void*ptr,float opt){
    vs_instance *s=instance(fx);
    switch(opcode){
    case 0: /* effOpen; start AFTER the VST2 instance is initialised */
        if(s&&!s->display_started){
            vs_midi_start(&s->midi_out);
            s->raw.dispatch=raw_input;
            s->raw.dispatch_arg=s;
            if(!s->raw.started)
                vs_rt_start(&s->raw,&s->lock,s->raw.config,s->deck,vs_raw_platter);
            atomic_store(&s->display_stop,0);
            if(pthread_create(&s->display_thread,NULL,vs_display_worker,s)==0)
                s->display_started=1;
        }
        return 1;
    case 1: /* effClose */
        if(s){
            atomic_store_explicit(&s->display_stop,1,memory_order_release);
            if(s->display_started)pthread_join(s->display_thread,NULL);
            dj_flush(s);
            vs_rt_stop(&s->raw);
            vs_midi_stop(&s->midi_out);
            pthread_mutex_lock(&s->lock);s->api->destroy(s->deck);pthread_mutex_unlock(&s->lock);
            pthread_mutex_destroy(&s->lock);free(s);
        }
        free(fx);return 1;
    case 2: return 1; /* effSetProgram */
    case 3: return 0; /* effGetProgram */
    case 4: return 1; /* effSetProgramName */
    case 5: if(ptr){snprintf((char*)ptr,24,"Default");return 1;}return 0;
    case 6: if(ptr){((char*)ptr)[0]=0;return 1;}return 0;
    case 7: /* effGetParamDisplay */
        if(ptr && s && param(index)){
           pthread_mutex_lock(&s->lock);
           char b[256];
           if(index>=DJ_FAV0&&index<=DJ_STEP15)snprintf(b,sizeof b,"%s",five_name(s->deck,(index-DJ_FAV0)%16,index>=DJ_STEP0));
           else if(index==DJ_BEND_MODE||index==DJ_STRIP_MODE)get_string_locked(s,VS_PARAMS[index].key,b,sizeof b);
           else if(index==DJ_WHEEL)get_string_locked(s,"dj5_letter",b,sizeof b);
           else if(index>=DJ_SYNC&&!VS_PARAMS[index].is_text&&!VS_PARAMS[index].momentary){
               float u=engine_value_locked(s,index);
               float x=VS_PARAMS[index].minval+u*(VS_PARAMS[index].maxval-VS_PARAMS[index].minval);
               if(index==DJ_ATTACK||index==DJ_RELEASE)snprintf(b,sizeof b,"%.1f ms",x);
               else if(index==DJ_DEPTH||index==DJ_SPEED)snprintf(b,sizeof b,"%.2fx",x);
               else if(index==DJ_INDEX)snprintf(b,sizeof b,"Step %02d",1+(int)lrintf(x));
               else if(index==DJ_KIT)snprintf(b,sizeof b,"Kit %02d",(int)lrintf(x));
               else if(index==DJ_SWING)snprintf(b,sizeof b,"%.0f%%",x);
               else snprintf(b,sizeof b,"%.0f%%",100*x);
           }else if(index==39){
               static const char*const status[]={"XY FALLBACK","RAW READY","RAW ACTIVE","RAW CONFIRMED"};
               char test[96]={0};
               get_string_locked(s,"test_count",test,sizeof test);
               unsigned taps=0;char motor[8]="OFF";
               (void)sscanf(test,"TAPS: %u  MOTOR: %7s",&taps,motor);
               snprintf(b,sizeof b,"%s %c T%u",status[s->raw.route.status],!strcmp(motor,"ON")?'+':'-',taps);
           }else if(index>=DJP_PROFILE&&index<=DJP_BINDING)dj_display(s,index,b,sizeof b);
           else get_string_locked(s,VS_PARAMS[index].key,b,sizeof(b));
           if(!b[0])snprintf(b,sizeof(b),"%.2f",engine_value_locked(s,index));
           snprintf((char*)ptr,24,"%.23s",b);
           pthread_mutex_unlock(&s->lock);return 1;
        }return 0;
    case 8: /* effGetParamName */
        if(ptr && param(index)){snprintf((char*)ptr,16,"%.15s",VS_PARAMS[index].name);return 1;}return 0;
    case 10: if(s){pthread_mutex_lock(&s->lock);s->sample_rate=(int)opt;vs_set_output_rate(s->deck,opt);pthread_mutex_unlock(&s->lock);}return 1;
    case 11: if(s)s->block_size=(int)value;return 1;
    case 12: /* effMainsChanged */
        if(!value&&s){pthread_mutex_lock(&s->lock);vs_release_controllers(s->deck);pthread_mutex_unlock(&s->lock);}
        return 1;
    case 23: /* effGetChunk: saved inside MPC project by the host */
        if(!s || !ptr)return 0;
        pthread_mutex_lock(&s->lock);
        memset(&s->chunk,0,sizeof s->chunk);
        s->chunk.magic=VS_SNAPSHOT_MAGIC;
        s->chunk.version=VS_SNAPSHOT_VERSION;
        s->chunk.bytes=(uint32_t)sizeof s->chunk;
        for(int i=0;i<VS_N_SAVED;i++)
            s->chunk.controls[i]=engine_value_locked(s,saved_controls[i]);
        /* Pattern presses are transient performances, not saved as a latch.
         * Older projects still restore correctly; CC1 mode uses reserved slot 12. */
        s->chunk.controls[1]=0.f;
        /* Slot 15 was zero-filled in regular projects. Save the assignment
           and the underlying pitch, never the temporary wheel deflection. */
        _Static_assert(VS_N_SAVED==15 && VS_CONTROL_SLOTS==16,"pitch wheel state slot moved");
        s->chunk.controls[15]=engine_value_locked(s,DJ_BEND_MODE);
        s->chunk.controls[4]=clamp01((vs_deck_pitch(s->deck)-VS_PARAMS[4].minval)/
                                   (VS_PARAMS[4].maxval-VS_PARAMS[4].minval));
        vs_snapshot_sources(s->deck,&s->chunk);
        int linked=0;
        for(int i=0;i<8;i++)linked|=s->chunk.cue_paths[i][0]!=0;
        if(!linked&&!s->chunk.bypass&&five_unchanged(&s->chunk.mix)){
            s->chunk.version=9u;
            s->chunk.bytes=(uint32_t)snapshot_bytes(9u);
        }
        s->chunk.checksum=chunk_checksum(&s->chunk);
        *(void**)ptr=&s->chunk; const size_t total=s->chunk.bytes;
        pthread_mutex_unlock(&s->lock);
        return (intptr_t)total;
    case 24: { /* effSetChunk: support both v0.2.6 and new cue-bearing snapshots */
        if(!s||!ptr)return 0;
        vs_project_snapshot restored;
        const void *takes=NULL;size_t take_bytes=0;
        if(value>=(intptr_t)offsetof(vs_project_snapshot,extra_cue_frames)){
            uint32_t version;memcpy(&version,(const unsigned char*)ptr+4,sizeof version);
            size_t n=snapshot_bytes(version);
            if((size_t)value<n)return 0;
            memset(&restored,0,sizeof restored);memcpy(&restored,ptr,n);
            if(!chunk_valid(&restored))return 0;
            take_bytes=(size_t)value-n;
            takes=(const unsigned char*)ptr+n;
            if(!vs_takes_valid(takes,take_bytes))return 0;
        }else if(value==(intptr_t)sizeof(vs_project_snapshot_v3)){
            vs_project_snapshot_v3 old;
            memcpy(&old,ptr,sizeof old);
            if(!chunk_valid_v3(&old))return 0;
            memset(&restored,0,sizeof restored);
            restored.magic=VS_SNAPSHOT_MAGIC;
            restored.version=old.version;
            restored.bytes=sizeof restored;
            restored.bank=old.bank;
            memcpy(restored.controls,old.controls,sizeof old.controls);
            memcpy(restored.paths,old.paths,sizeof old.paths);
            memcpy(restored.cue_bits,old.cue_bits,sizeof old.cue_bits);
            memcpy(restored.cue_frames,old.cue_frames,sizeof old.cue_frames);
        }else if(value==(intptr_t)sizeof(vs_project_snapshot_v1)){
            vs_project_snapshot_v1 old;
            memcpy(&old,ptr,sizeof old);
            if(!chunk_valid_v1(&old))return 0;
            memset(&restored,0,sizeof restored);
            restored.magic=VS_SNAPSHOT_MAGIC;
            /* Preserve the source version so appended v3 audio settings
             * are not overwritten by unused slots in a v1 snapshot. */
            restored.version=1u;
            restored.bytes=sizeof restored;
            restored.bank=old.bank;
            memcpy(restored.controls,old.controls,sizeof old.controls);
            memcpy(restored.paths,old.paths,sizeof old.paths);
        }else return 0;
        for(int i=0;i<(restored.version>=3u?VS_N_SAVED:VS_OLD_N_SAVED);i++)
            if(saved_controls[i]!=4&&saved_controls[i]!=7)
                fx->setParameter(fx,saved_controls[i],restored.controls[i]);
        pthread_mutex_lock(&s->lock);
        /* Ignore unused slot contents from older snapshots. */
        float bm=restored.version>=9u?restored.controls[15]:0.f;
        int mode=bm==1.f?2:bm==.5f?1:0;
        vs_release_controllers(s->deck);
        s->api->set_param(s->deck,VS_PARAMS[DJ_BEND_MODE].key,VS_PARAMS[DJ_BEND_MODE].choices[mode]);
        s->values[DJ_BEND_MODE]=mode*.5f;
        /* Restore both faders without recording a touch. */
        s->pitch_pending=0;
        set_pitch_locked(s,restored.controls[4],0);
        s->pitch_in=pitch_code(vs_deck_pitch(s->deck));
        s->touch_fader_pending=0;
        s->dj_fader_dirty=0;
        s->values[7]=s->auto_lane[VS_AUTO_FADER]=s->midi_lane[VS_AUTO_FADER]=restored.controls[7];
        vs_dj_fader(s->deck,restored.controls[7]);
        vs_restore_sources(s->deck,&restored);
        pthread_mutex_unlock(&s->lock);
        return 1;
    }
    case 25: /* effProcessEvents: VstEvents then VstMidiEvent */
        if(s && ptr){
            const unsigned char *evs=(const unsigned char*)ptr;
            int count=*(const int32_t*)evs;
            if(count<0||count>65536)return 0;
            const unsigned char *const*events=(const unsigned char*const*)(evs+2*sizeof(intptr_t));
            pthread_mutex_lock(&s->lock);
            for(int n=0;n<count;n++){
                const unsigned char *e=events[n];if(!e||*(const int32_t*)e!=1)continue;
                int32_t bytes=*(const int32_t*)(e+4);
                if(bytes<27)continue;
                int delta=*(const int32_t*)(e+8);if(delta<0)delta=0;
                const unsigned char *m=e+24;
                /* The last consecutive CC110 at one offset is the audible
                   value. Never combine a movement across a trigger. */
                int last=s->event_count-1;
                if(last>=0&&m[0]==0xbf&&m[1]==VS_CC_FADER&&
                   s->events[last].offset==delta&&
                   !memcmp(s->events[last].data,m,2)){
                    s->events[last].data[2]=m[2];continue;
                }
                if(s->event_count==512){
                    if(!priority_release(s,m))continue;
                    /* Preserve releases even when every normal slot was used.
                       Evict one non-release, keeping all remaining offsets. */
                    int j=511;
                    while(j>=0&&priority_release(s,s->events[j].data))j--;
                    if(j<0)j=511;
                    memmove(&s->events[j],&s->events[j+1],(size_t)(511-j)*sizeof(s->events[0]));
                    s->event_count--;
                }
                int k=s->event_count++;
                while(k>0&&s->events[k-1].offset>delta){s->events[k]=s->events[k-1];k--;}
                s->events[k].offset=delta;
                memcpy(s->events[k].data,e+24,3);
            }
            pthread_mutex_unlock(&s->lock);
        }return 1;
    case 26: return param(index) && VS_PARAMS[index].automatable ? 1:0;
    case 29: if(ptr && index==0){snprintf((char*)ptr,24,"Default");return 1;}return 0;
    case 35: return 2; /* kPlugCategSynth */
    case 45: if(ptr){snprintf((char*)ptr,64,VS_RAW_NAME);return 1;}return 0;
    case 47: if(ptr){snprintf((char*)ptr,64,"VinylG2");return 1;}return 0;
    case 48: if(ptr){snprintf((char*)ptr,64,VS_RAW_NAME);return 1;}return 0;
    case 49: return 2034;
    case 51: /* effCanDo */
        if(ptr){const char *q=(const char*)ptr;
            if(!strcmp(q,"receiveVstEvents")||!strcmp(q,"receiveVstMidiEvent"))return 1;
        }return 0;
    case 52: return 0; /* effGetTailSize */
    case 58: return 2400;
    default: return 0;
    }
}
__attribute__((visibility("default"))) AEffect *VSTPluginMain(audioMasterCallback master){
    if(!master)return NULL;
    AEffect *fx=calloc(1,sizeof(*fx));vs_instance *s=calloc(1,sizeof(*s));
    if(!fx||!s){free(fx);free(s);return NULL;}
    atomic_init(&s->read_pos,0);atomic_init(&s->write_pos,0);
    atomic_init(&s->writing,0);atomic_init(&s->rendering,0);
    atomic_init(&s->midi_out.head,0);
    atomic_init(&s->midi_out.tail,0);
    atomic_init(&s->midi_out.stop,0);
    atomic_init(&s->midi_out.ready,0);
    atomic_init(&s->midi_out.overflow,0);
    s->api=mpc_engine();s->master=master;s->fx=fx;atomic_init(&s->display_stop,0);
    atomic_init(&s->pending_motor,-1);
    atomic_init(&s->pending_pattern,-1);
    for(int i=0;i<VS_PARAM_COUNT;i++)atomic_init(&s->pending_reset[i],0);
    if(pthread_mutex_init(&s->lock,NULL)){free(fx);free(s);return NULL;}
    for(int i=0;i<DJ_PROFILES;i++)dj_init(&s->dj[i]);
    snprintf(s->dj_status,sizeof s->dj_status,"Ready");
    char sampledir[4096]={0};
    Dl_info di={0};
    if(dladdr((void*)VSTPluginMain,&di)&&di.dli_fname){
        snprintf(sampledir,sizeof(sampledir),"%s",di.dli_fname);
        char *slash=strrchr(sampledir,'/');if(slash){
            size_t prefix=(size_t)(slash-sampledir);
            if(prefix+sizeof("/raw-touch.conf")<=sizeof(s->raw.config)){
                memcpy(s->raw.config,sampledir,prefix);
                memcpy(s->raw.config+prefix,"/raw-touch.conf",sizeof("/raw-touch.conf"));
            }
            char djpath[4096];
            for(int i=0;i<DJ_PROFILES;i++){
                int n=snprintf(s->dj_path[i],sizeof s->dj_path[i],
                               "%.*s/samples/.mpc-dj-controller-%d.conf",(int)prefix,sampledir,i+1);
                if(n<0||(size_t)n>=sizeof s->dj_path[i])s->dj_path[i][0]=0;
                int loaded=dj_load(&s->dj[i],s->dj_path[i]);
                if(!loaded&&i==0&&prefix+sizeof("/dj-controller.conf")<=sizeof djpath){
                    memcpy(djpath,sampledir,prefix);
                    strcpy(djpath+prefix,"/dj-controller.conf");
                    dj_load(&s->dj[0],djpath);
                }
            }
            if(prefix+sizeof("/samples")<=sizeof sampledir)strcpy(slash,"/samples");
            else sampledir[0]=0;
        }
        else snprintf(sampledir,sizeof(sampledir),"samples");
    }
    s->deck=s->api->create(sampledir[0]?sampledir:NULL);
    if(!s->deck){pthread_mutex_destroy(&s->lock);free(fx);free(s);return NULL;}
    strip_sync_profile(s);
    fx->magic=0x56737450;
    fx->dispatcher=dispatch;
    fx->process=process;fx->processReplacing=render;
    fx->setParameter=set_float;fx->getParameter=get_float;
    atomic_init(&s->lit_row,0);
    float initial[OVERVIEW_COLS];vs_overview_copy(s->deck,initial);
    for(int i=0;i<OVERVIEW_COLS;i++)atomic_init(&s->overview[i],initial[i]);
    fx->numPrograms=1;fx->numParams=VS_PARAM_COUNT;
    fx->numInputs=0;fx->numOutputs=2;
    fx->flags=(1<<4)|(1<<5)|(1<<8); /* replacing, program chunks, instrument */
    fx->uniqueID=('V'<<24)|('n'<<16)|('R'<<8)|'T';
    s->cap_frame=-1;s->spin_frame=-1;
    s->pitch_in=8192;
    fx->version=2034;fx->object=s;fx->user=(void*)master;
    for(int i=0;i<VS_PARAM_COUNT;i++)s->values[i]=VS_PARAMS[i].default_norm;
    for(int i=0;i<VS_AUTO_COUNT;i++)s->auto_lane[i]=s->midi_lane[i]=VS_PARAMS[VS_AUTO_FIRST+i].default_norm;
    s->sample_rate=44100;s->block_size=128;
    return fx;
}
