#ifndef _GNU_SOURCE
#define _GNU_SOURCE 1
#endif
/* Vinyl Scratch G2 - SC1000 scratch deck for Open MPC's VST2 wrapper.
 * Copyright (c) 2026 Vinyl Scratch G2 contributors; MIT for the MPC host code. SC1000 voice is GPL-2.0-only.
 * The shipped sample directory is empty. User-loaded samples and saved banks are supported.
 * Never performs file I/O, allocation or locks inside render().
 */
#include "engine.h"
#include "live_timing.h"
#include "browser.h"
#include "vs_project_state.h"
#include <pthread.h>
#include <stdatomic.h>
#include <strings.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <sys/stat.h>
#include <unistd.h>
#include <limits.h>
#include "sc1000/SC1000Voice.h"
#include "sc1000/platter.h"
#include "sc1000/automation.h"
#include "sc1000/phrases.h"
#include "sc1000/gestures.h"
#include "sc1000/routines.h"
#include "sc1000/battle.h"
#include "raw_touch.h"

#define SR 44100
#define BASE_RPS (5./9.)
#define MAX_SLOTS 8
#define ALL_SLOTS 16
#define MAX_SECONDS 45
#define PI 3.14159265358979323846

#define WAVE_BINS 24
#include "precision_wave.h"
#include "five_live.h"
typedef struct {
    int mode, channel, bottom, top, phase, retry, learn_channel, first, last;
    int held;
    uint8_t down[128];
    double release_at,setup_end;
    /* Per-instance smoothing runs on the audio clock, never a UI timer. */
    int tracking,previous_key;
    double last_note,last_up;
    unsigned total,left;
    float from,goal;
} Strip;

/* Key 37 G2 fresh project: Bank A, Pad Perform Notes, C major, C0.
 * Akai names MIDI note 36 C1, so C0 is MIDI note 24. */
static const unsigned char kDefaultBankANotes[16]={
    24,26,28,29,31,33,35,36,38,40,41,43,45,47,48,50
};
static const unsigned char default_b[16]={52,53,55,57,59,60,62,64,65,67,69,71,72,74,76,77};
static const int b_pattern[16]={5,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23};
typedef struct sample { float *data; uint32_t frames; struct sample *next; _Atomic unsigned refs; char path[VS_SOURCE_PATH_MAX]; char name[128]; float wave[WAVE_BINS]; VSPrecisionPeak deck_peaks[VS_PRECISION_DECK], sample_peaks[VS_PRECISION_SAMPLES]; } sample_t;
typedef struct {
    sample_t *slots[ALL_SLOTS];
    _Atomic(sample_t*) pending[ALL_SLOTS];
    _Atomic(sample_t*) retired;
    vs_browser_t *browser;
    sample_t *audition;
    _Atomic(sample_t*) pending_audition;
    _Atomic unsigned cancel_audition;
    double audition_head,host_rate;
    SCVoice voice;
    double speed,voice_gain,phase;
    unsigned quantum, slip_left;
    int carry_active, carry_prime, carry_touch;
    double carry_seed;
    int last_pattern;
    float pad_gain, live_gain, gain_target, gain_delta;
    unsigned gain_left;
    int preset_cut;
    VSPlatter platter;
    VSHandVelocity hand;
    unsigned long long live_grab_id;
    double live_grab_start, replay_rate;
    int replay_grab;

    pthread_mutex_t source_mu; /* never taken by render() */
    char sources[ALL_SLOTS][VS_SOURCE_PATH_MAX];
    int bank_number, active_bank;
    int slot, pattern, curve, hamster, motor, touch, rpm, reset, pitch_range;
    Strip strip;
    uint16_t strip_bindings[128]; /* active external profile, not part of the project */
    uint16_t strip_all_bindings[128]; /* recommendations also check inactive profiles */
    int bend_mode,bend_delta; /* signed 14-bit wheel displacement, never latched in a save */
    int modwheel_mode; /* 0: CC1 scratch, 1: CC1 crossfader */
    unsigned char extra[4][16],stage[16],enabled[4];
    int learning,step,conflict;
    unsigned char b_note[16], b_stage[16];
    int b_custom,b_learning,b_next,b_conflict,a13_down;
    int cut_pad; /* momentary learned MIDI gate: silence while down, restore on note-off */
    int cut_note_custom, cut_note, cut_learn_active, cut_learn_conflict;
    int last_midi_note, last_midi_channel, last_midi_velocity, last_midi_down;
    unsigned midi_cut_revision; /* diagnostic UI refresh only on CUT-related events */
    unsigned legacy_pad_gates; /* edges only, never sustains playback */
    int cc_pad_down;
    int midi_pattern_selected; /* selected technique for CC20 */
    /* Actual Bank A MIDI note numbers learned in Pad Perform > Notes. The
     * active mapping is replaced only after 16 distinct Note On events. */
    unsigned char bank_a_note[16], bank_a_candidate[16];
    int bank_a_custom, bank_a_learn_active, bank_a_learn_next;
    int bank_a_duplicate, bank_a_last_note;
    unsigned bank_a_revision;
    int map_view,map_pad,map_mode,map_pending;
    char map_path[4096],map_msg[32];
    unsigned char map_write[96];
    float pitch, scratch, crossfade, bpm, cue_fade, cut_in, mute_gain;
    double head;
    double visual_phase; /* touch phase while gripped, PCM displacement otherwise */
    unsigned wave_revision;
    float wave_cursor;
    int wave_seek_seen, wave_control;
    double last_wave_frame;
    float touch_x,touch_y;
    float wave_touch_x,wave_touch_y,wave_last_x;
    int wave_pending,wave_held;
    double wave_at;
    double audio_clock;  /* rendered frame count, used to time platter-angle gestures */
    int dj_held;
    int raw_held; /* kernel-confirmed contact, not the host XY idle heuristic */
    int xy_pending; /* bit mask of X/Y awaiting one coalesced XYPad move */
    double xy_at;
    int scratch_control;
    double last_scratch_frame;
    unsigned test_taps;
    /* Main cue + eight hot cues, saved for all eight sample slots. */
    double cue_points[ALL_SLOTS][9];
    uint32_t cue_valid[ALL_SLOTS];
    unsigned active_cue[ALL_SLOTS]; /* most recently selected cue per sample slot */
    int hot_store, hold_cue, base_slot, bypass;
    unsigned pinned; /* render-owned overrides of browser paths */
    _Atomic unsigned pending_cue_clear[ALL_SLOTS];
    Studio studio;
} deck_t;

static float clampf(float v, float a, float b) {return v<a?a:(v>b?b:v);}
static unsigned read16(const unsigned char *p) {return (unsigned)p[0] | ((unsigned)p[1]<<8);}
static unsigned read32(const unsigned char *p) {return read16(p) | (read16(p+2)<<16);}
static float sample_read(const unsigned char *p, int format, int bits) {
    if (format == 3 && bits == 32) { float v; memcpy(&v,p,4); return isfinite(v)?clampf(v,-1,1):0; }
    if (format != 1) return 0;
    if (bits == 8) return ((int)p[0]-128)/128.f;
    if (bits == 16) return (float)(int16_t)read16(p)/32768.f;
    if (bits == 24) { int v=(int)p[0]|((int)p[1]<<8)|((int)p[2]<<16); if(v&0x800000)v|=~0xffffff; return v/8388608.f; }
    if (bits == 32) return (float)(int32_t)read32(p)/2147483648.f;
    return 0;
}
/* Decode a bounded, uncompressed WAV and resample to fixed 44.1k, stereo. */
static int load_wav(sample_t *s, const char *path) {
    FILE *f=fopen(path,"rb"); if(!f) return 0;
    unsigned char h[12]; if(fread(h,1,12,f)!=12||memcmp(h,"RIFF",4)||memcmp(h+8,"WAVE",4)) {fclose(f);return 0;}
    unsigned char *raw=NULL; size_t rawsize=0;
    unsigned format=0,ch=0,hz=0,bits=0,align=0; int okay=1;
    for(int chunks=0;chunks<100 && okay;chunks++) {
        unsigned char c[8]; if(fread(c,1,8,f)!=8) break;
        uint32_t len=read32(c+4); if(len>SR*MAX_SECONDS*32u) {okay=0;break;}
        if(!memcmp(c,"fmt ",4) && len>=16 && len<4096) {
            unsigned char b[4096]; if(fread(b,1,len,f)!=len) {okay=0;break;}
            format=read16(b); ch=read16(b+2); hz=read32(b+4); align=read16(b+12); bits=read16(b+14);
        } else if(!memcmp(c,"data",4)) {
            raw=(unsigned char*)malloc(len?len:1); if(!raw||fread(raw,1,len,f)!=len) {okay=0;break;}
            rawsize=len;
        } else if(fseek(f,(long)len,SEEK_CUR)) {okay=0;break;}
        if(len&1u) if(fseek(f,1,SEEK_CUR)) {okay=0;break;}
        if(raw && format) break;
    }
    fclose(f);
    if(!okay||!raw||!(format==1||format==3)||!(ch==1||ch==2)||hz<8000||hz>192000||
       !((format==3 && bits==32)||(format==1 && (bits==8||bits==16||bits==24||bits==32)))||
       align!=ch*(bits/8)||rawsize<align) {free(raw);return 0;}
    uint32_t sourceframes=(uint32_t)(rawsize/align);
    if(sourceframes>(uint64_t)hz*MAX_SECONDS) sourceframes=hz*MAX_SECONDS;
    uint64_t frames64=(uint64_t)sourceframes*SR/hz;
    if(frames64<2 || frames64>(uint64_t)SR*MAX_SECONDS) {free(raw);return 0;}
    s->frames=(uint32_t)frames64;
    s->data=(float*)calloc((size_t)s->frames*2,sizeof(float));
    if(!s->data){free(raw);s->frames=0;return 0;}
    unsigned bytes=bits/8;
    for(uint32_t i=0;i<s->frames;i++) {
        double ix=(double)i*hz/SR;
        uint32_t j=(uint32_t)ix,k=j+1<sourceframes?j+1:j; float t=(float)(ix-j);
        for(unsigned c=0;c<2;c++) {
            unsigned channel=ch==1?0:c;
            float a=sample_read(raw+(size_t)j*align+channel*bytes,format,bits);
            float b=sample_read(raw+(size_t)k*align+channel*bytes,format,bits);
            s->data[(size_t)i*2+c]=a+(b-a)*t;
        }
    }
    free(raw);return 1;
}
#include "decode_ffmpeg.h"

/* Per-sample visual waveform, 24 signed-energy envelopes (no fake peaks).
 * Computed only by a loader worker, never by audio render(). */
static void compute_waveform(sample_t *s) {
    if(!s||!s->data||s->frames<4)return;
    vs_precision_peaks(s->data,s->frames,s->deck_peaks,VS_PRECISION_DECK);
    vs_precision_peaks(s->data,s->frames,s->sample_peaks,VS_PRECISION_SAMPLES);
    float largest=0.f;
    for(int bin=0;bin<WAVE_BINS;bin++){
        size_t start=(size_t)s->frames*bin/WAVE_BINS;
        size_t end=(size_t)s->frames*(bin+1)/WAVE_BINS;
        double sum=0; size_t n=0;
        for(size_t j=start;j<end;j+=8){
            float l=s->data[2*j],r=s->data[2*j+1];
            sum+=(fabsf(l)+fabsf(r))*.5f; ++n;
        }
        s->wave[bin]=n?(float)(sum/(double)n):0.f;
        if(s->wave[bin]>largest)largest=s->wave[bin];
    }
    if(largest>0.00001f)for(int i=0;i<WAVE_BINS;i++){
        float x=powf(s->wave[i]/largest,.7f);
        s->wave[i]=x>0.0001f?(.10f+.90f*x):0.f;
    }
}

static int choose(const char *s,const char *const *arr,int n,int fallback){for(int i=0;i<n;i++)if(!strcmp(s,arr[i]))return i;return fallback;}
/* All sample buffers are allocated and decoded off the audio thread.
 * A loaded sample is handed to render() with one atomic pointer exchange.
 * Old sample buffers go on a lock-free retirement list and are freed by the
 * next worker operation (or during destroy), never inside render(). */
static sample_t *new_sample(void){
    sample_t *s=calloc(1,sizeof(*s));if(s)atomic_init(&s->refs,1);return s;
}
static void free_sample(const sample_t *s){
    if(s&&atomic_fetch_sub_explicit(&((sample_t*)s)->refs,1,memory_order_acq_rel)==1){
        free(s->data);free((void*)s);
    }
}
static void reclaim(deck_t *d){
    sample_t *p=atomic_exchange_explicit(&d->retired,NULL,memory_order_acq_rel);
    while(p){sample_t *next=p->next;free_sample(p);p=next;}
}
static int decode_path(sample_t *s,const char *path){
    const char*ext=strrchr(path,'.');
    if(!ext)return 0;
    if(!strcasecmp(ext,".wav")||!strcasecmp(ext,".wave"))
        return load_wav(s,path);

#ifdef VS_ENABLE_FFMPEG
    return vs_load_with_ffmpeg(s,path);
#else
    return 0;
#endif
}
static int load_from_browser(void *inst,int slot,const char *path){
    deck_t*d=(deck_t*)inst;
    if(!d||slot< -2||slot>=ALL_SLOTS)return 0;
    if(slot==-2){
        free_sample(atomic_exchange_explicit(&d->pending_audition,NULL,memory_order_acq_rel));
        atomic_store_explicit(&d->cancel_audition,1,memory_order_release);
        return 1;
    }
    sample_t*s=new_sample();if(!s)return 0;
    if(path && path[0]){
        snprintf(s->path,sizeof s->path,"%s",path);
        int decoded=decode_path(s,path);
        if(decoded<=0||!s->data||s->frames<4){free_sample(s);return decoded<0?-1:0;}
        const char *base=strrchr(path,'/');
        snprintf(s->name,sizeof s->name,"%.127s",base?base+1:path);
        compute_waveform(s);
    }else snprintf(s->name,sizeof s->name,"Empty");
    if(slot==-1){
        free_sample(atomic_exchange_explicit(&d->pending_audition,s,memory_order_acq_rel));
        reclaim(d);
        return 1;
    }
    free_sample(atomic_exchange_explicit(&d->pending_audition,NULL,memory_order_acq_rel));
    atomic_store_explicit(&d->cancel_audition,1,memory_order_release);
    pthread_mutex_lock(&d->source_mu);
    int changed=strcmp(d->sources[slot],path?path:"")!=0;
    snprintf(d->sources[slot],sizeof d->sources[slot],"%s",path?path:"");
    if(changed)atomic_store_explicit(&d->pending_cue_clear[slot],1,memory_order_release);
    pthread_mutex_unlock(&d->source_mu);
    sample_t *old=atomic_exchange_explicit(&d->pending[slot],s,memory_order_acq_rel);
    free_sample(old); /* a pending sample never belonged to render() */
    reclaim(d);
    return 1;
}
static void copy_sources(void *context,char paths[8][4096]){
    deck_t*d=(deck_t*)context;
    pthread_mutex_lock(&d->source_mu);
    memcpy(paths,d->sources,MAX_SLOTS*VS_SOURCE_PATH_MAX);
    pthread_mutex_unlock(&d->source_mu);
}
#include "pad_map.h"
static void *create(const char *dir){
    deck_t *d=(deck_t*)calloc(1,sizeof(*d));if(!d)return NULL;
    if(pthread_mutex_init(&d->source_mu,NULL)!=0){free(d);return NULL;}
    init_studio(&d->studio,dir);
    d->slot=0;d->motor=0;d->host_rate=SR;d->rpm=0;d->bpm=100;d->crossfade=1;d->cue_fade=1;d->mute_gain=1;
    d->live_gain=d->gain_target=1.f;d->cut_in=.035f;d->voice.rng=0xbeefface;
    atomic_init(&d->pending_audition,NULL);
    atomic_init(&d->cancel_audition,0);
    d->touch_x=d->touch_y=.5f;d->wave_touch_x=.5f;
    d->bank_number=1;d->active_bank=0;d->midi_pattern_selected=1;
    memcpy(d->bank_a_note,kDefaultBankANotes,sizeof d->bank_a_note);
    memcpy(d->b_note,default_b,16);
    map_load(d,dir);
    memset(d->bank_a_candidate,255,sizeof(d->bank_a_candidate));
    d->bank_a_last_note=-1;
    d->last_midi_note=-1;
    for(int i=0;i<ALL_SLOTS;i++){
        atomic_init(&d->pending[i],NULL);
        atomic_init(&d->pending_cue_clear[i],0);
        if(!dir||i>=MAX_SLOTS)continue;
        char path[1024];
#ifdef VS_ENABLE_FFMPEG
        const char *const exts[]={"wav","mp3","flac"};
        char winner[1024]={0};
#ifndef VS_ARM64_FALLBACK
        struct stat newest={0};
#endif
        for(size_t j=0;j<sizeof(exts)/sizeof(exts[0]);j++){
            int n=snprintf(path,sizeof path,"%s/%d.%s",dir,i+1,exts[j]);
            if(n<=0||n>=(int)sizeof path)continue;
#ifdef VS_ARM64_FALLBACK
            /* The fallback build lacks an ARM64 sysroot for struct stat;
             * avoid host-ABI struct stat field access. Prefer first match. */
            FILE*check=fopen(path,"rb");if(!check)continue;fclose(check);
            if(!winner[0])snprintf(winner,sizeof winner,"%s",path);
#else
            struct stat st;
            if(stat(path,&st)!=0||!S_ISREG(st.st_mode))continue;
            if(!winner[0]||st.st_mtime>=newest.st_mtime){snprintf(winner,sizeof winner,"%s",path);newest=st;}
#endif
        }
        if(winner[0]){sample_t*sm=new_sample();if(sm){if(decode_path(sm,winner)>0){const char *base=strrchr(winner,'/');snprintf(sm->name,sizeof sm->name,"%.127s",base?base+1:winner);d->slots[i]=sm;compute_waveform(sm);snprintf(d->sources[i],sizeof d->sources[i],"%s",winner);memcpy(sm->path,d->sources[i],sizeof sm->path);}else free_sample(sm);}}
#else
        int n=snprintf(path,sizeof path,"%s/%d.wav",dir,i+1);
        if(n>0 && n<(int)sizeof path){sample_t*sm=new_sample();if(sm){if(load_wav(sm,path)){const char *base=strrchr(path,'/');snprintf(sm->name,sizeof sm->name,"%.127s",base?base+1:path);d->slots[i]=sm;compute_waveform(sm);snprintf(d->sources[i],sizeof d->sources[i],"%s",path);memcpy(sm->path,d->sources[i],sizeof sm->path);}else free_sample(sm);}}
#endif
    }
    atomic_init(&d->retired,NULL);
    if(dir){
        d->browser=vs_browser_create(dir,load_from_browser,d);
        if(d->browser)vs_browser_set_sources_callback(d->browser,copy_sources);
    }
    return d;
}
static void destroy(void *inst){
    deck_t*d=(deck_t*)inst;if(!d)return;
    vs_browser_destroy(d->browser); /* worker cannot publish any more samples */
    for(int i=0;i<ALL_SLOTS;i++){
        free_sample(d->slots[i]);
        free_sample(atomic_exchange(&d->pending[i],NULL));
    }
    free_sample(d->audition);
    free_sample(atomic_exchange(&d->pending_audition,NULL));
    for(int i=0;i<2;i++){free(d->studio.clips[i].buf);free(d->studio.clips[i].dry);}
    reclaim(d);pthread_mutex_destroy(&d->source_mu);free(d);
}
static inline void reset_voice(deck_t *d){
    d->voice=(SCVoice){.rng=0xbeefface};d->speed=d->voice_gain=0.;
    d->quantum=d->slip_left=0;d->last_pattern=0;d->pad_gain=0.f;
    d->carry_active=d->carry_prime=0;
}
static inline void clear_grip(deck_t *d){
    d->platter=(VSPlatter){0};d->hand=(VSHandVelocity){0};d->raw_held=0;d->dj_held=0;d->replay_grab=0;d->xy_pending=0;d->wave_pending=d->wave_held=0;d->wave_touch_x=.5f;d->wave_touch_y=0.f;d->slip_left=0;
    d->carry_active=d->carry_prime=0;
    d->wave_control=d->wave_seek_seen=d->scratch_control=0;
}
static inline double clock_seconds(const deck_t *d){return d->audio_clock/d->host_rate;}
static inline double nominal_rpm(const deck_t *d){return d->rpm==2?1.3:(d->rpm==1?.75:5./9.);}
static inline void align_record(deck_t *d){
    d->visual_phase=vs_turn_wrap(d->head*BASE_RPS/SR);
}
float vs_record_phase(const void *deck){return (float)((const deck_t*)deck)->visual_phase;}
/* Pure readout. Never send preset edges to the real control or capture port. */
int vs_fader_gated(const void*deck){
    const deck_t*d=deck;
    return (d->pattern&&!d->hold_cue&&d->preset_cut)||d->cut_pad||d->a13_down;
}
float vs_fader_display(const void *deck){
    const deck_t*d=deck;
    return vs_fader_gated(deck)?(d->hamster?1.f:0.f):d->crossfade;
}
static void trigger_pattern(deck_t *d,int pattern){
    Studio*v=&d->studio;
    if(pattern&&!v->internal){
        stop_custom(v);
        if(v->m.grid){
            double scale=(double[]){1,1,2,4,3}[v->m.grid],now=v->ppq*scale;
            double next=ceil(now-.001);
            if(((int64_t)next&1)&&scale!=3)next+=v->m.swing/200.;
            if(next>now+.001){v->queued=pattern;v->quant_due=next/scale;return;}
        }
    }
    d->preset_cut=0;
    if(d->pattern!=pattern)d->bank_a_revision++;
    d->pattern=pattern;
    d->phase=0.;
    if(pattern)d->cue_fade=0.f; /* de-click the jump back to the cue on retrigger */
}
/* All positions are in the engine's fixed 44.1 kHz sample-frame domain.
 * CUE and HOT CUE do not stop/restart the virtual motor. */
static void cue_jump(deck_t *d,int which){
    sample_t *s=d->slots[d->slot];
    if(!s||!s->data||s->frames<4)return;
    if(which<0||which>8)return;
    stop_custom(&d->studio);d->studio.revision++;
    d->active_cue[d->slot]=(unsigned)which;
    d->head=(d->cue_valid[d->slot]&(1u<<which))?d->cue_points[d->slot][which]:0.0;
    if(d->head>=s->frames||d->head<0)d->head=0;
    if(which>0&&d->studio.m.edit[which-1].back){
        double end=d->studio.m.edit[which-1].to*s->frames;
        d->head=fmax(d->head,end-1);
    }
    align_record(d);
    trigger_pattern(d,0);
    d->cue_fade=0.f;
    reset_voice(d);clear_grip(d);
}
static void cue_store(deck_t *d,int which){
    sample_t *s=d->slots[d->slot];
    if(!s||!s->data||s->frames<4)return;
    d->cue_points[d->slot][which]=d->head;
    d->cue_valid[d->slot]|=1u<<which;
    d->active_cue[d->slot]=(unsigned)which;
}
static void cue_hold(deck_t *d,int enabled){
    if(enabled&&!d->hold_cue){d->hold_cue=1;cue_jump(d,0);}
    else if(!enabled&&d->hold_cue){d->hold_cue=0;if(!d->motor)d->speed=0.f;cue_jump(d,0);}
}
static int hot_target(const deck_t*d,int which){
    const int i=7+which;
    return !d->bypass&&d->slots[i]&&d->slots[i]->data?i:d->base_slot;
}
static void switch_deck(deck_t*d,int target){
    if(d->slot==target)return;
    stop_custom(&d->studio);d->studio.revision++;
    d->slot=target;d->wave_revision++;d->bank_a_revision++;
    d->head=0;align_record(d);trigger_pattern(d,0);reset_voice(d);clear_grip(d);
    d->cue_fade=0.f;
}
static void retire_sample(deck_t*d,sample_t*s);
/* All slots share immutable decoded PCM. Each pad owns only its marker.
 * The VST render lock serializes pad operations and project snapshots. */
static void pin_mark(deck_t*d,int which,int source,double frame){
    int j=7+which;
    sample_t*s=d->slots[source],*old=d->slots[j];
    if(!s||!s->data||!s->path[0])return;
    if(s!=old){
        atomic_fetch_add_explicit(&s->refs,1,memory_order_relaxed);
        d->slots[j]=s;
        retire_sample(d,old);
        memset(d->cue_points[j],0,sizeof d->cue_points[j]);
        d->cue_valid[j]=0;
    }
    d->pinned|=1u<<(which-1);
    d->cue_points[j][which]=frame;
    d->cue_valid[j]|=1u<<which;
    d->active_cue[j]=which;
    d->bank_a_revision++;
}
/* Leave ordinary single-record projects untouched until the record changes. */
static void keep_marks(deck_t*d){
    int base=d->base_slot;
    if(d->bypass)return;
    for(int k=1;k<=8;k++)
        if((d->cue_valid[base]&(1u<<k))&&hot_target(d,k)==base)
            pin_mark(d,k,base,d->cue_points[base][k]);
}
static void hot_trigger(deck_t*d,int which){
    if(which<1||which>8)return;
    int target=hot_target(d,which);
    if(d->hot_store){
        d->studio.m.edit[which-1].to=1;d->studio.revision++;
        if(target==d->slot)cue_store(d,which);
        else if(!d->bypass){
            pin_mark(d,which,d->slot,d->head);
            if(d->slots[d->slot]&&d->slots[7+which]==d->slots[d->slot])d->slot=7+which;
        }
        d->hot_store=0;return;
    }
    switch_deck(d,target);
    cue_jump(d,which);
}
/* Keep the familiar MIDI notes unless a learned scratch or CUT pad owns
 * one. Use a separate upper range (not legacy patterns or sample slots). */
static void hot_midi_notes(const deck_t *d,int notes[8]){
    unsigned char used[128]={0};
    for(int i=0;i<16;i++)if(d->bank_a_note[i]<128)used[d->bank_a_note[i]]=1;
    if(d->cut_note_custom&&d->cut_note>=0&&d->cut_note<128)used[d->cut_note]=1;
    for(int i=0;i<16;i++)used[d->b_note[i]]=1;
    for(int b=0;b<4;b++)if(d->enabled[b])for(int i=0;i<16;i++)used[d->extra[b][i]]=1;
    int next=88;
    for(int i=0;i<8;i++){
        int preferred=i<4?60+i:92+i-4;
        if(!used[preferred])notes[i]=preferred;
        else {
            while(next<128&&(used[next]))next++;
            notes[i]=next<128?next++:-1;
        }
        if(notes[i]>=0)used[notes[i]]=1;
    }
}
static double sample_position(const deck_t *d){
    const sample_t *s=d->slots[d->slot];
    return (s&&s->frames>1)?fmin(1.,fmax(0.,d->head/(s->frames-1))):0.;
}
static void seek_sample(deck_t *d,double position){
    const sample_t *s=d->slots[d->slot];
    if(!s||s->frames<4||!isfinite(position))return;
    d->head=fmin(1.,fmax(0.,position))*(s->frames-1);
    align_record(d);
    clear_grip(d);
    d->pattern=d->last_pattern=0;
    d->phase=0.;d->quantum=0;d->cue_fade=0.f;
    if(!d->motor&&!d->hold_cue)reset_voice(d);
}
static int extra_pad(const deck_t*d,int note){
    for(int b=0;b<4;b++)if(d->enabled[b])
        for(int i=0;i<16;i++)if(d->extra[b][i]==note)return b*16+i;
    return -1;
}
static int occupied(const deck_t*d,int b,int n){
    if(memchr(d->bank_a_note,n,16)||memchr(d->b_note,n,16)||
       (d->cut_note_custom&&d->cut_note==n))return 1;
    for(int j=0;j<4;j++)if(j!=b&&d->enabled[j]&&memchr(d->extra[j],n,16))return 1;
    return 0;
}
static uint32_t take_hash(const unsigned char*p,size_t n){
    uint32_t h=2166136261u;
    for(size_t k=0;k<n;k++)h=(h^p[k])*16777619u;
    return h;
}
int vs_takes_valid(const void*data,size_t n){
    if(!n)return 1;
    if(!data||n<12+VS_TAKE_SLOTS*sizeof(VSTakeInfo)||n>VS_TAKE_MAX_BYTES)return 0;
    const unsigned char*p=data;uint32_t head[3];memcpy(head,p,12);
    if(head[0]!=0x31504b54u||head[1]!=n||head[2]!=take_hash(p+12,n-12))return 0;
    size_t at=12;unsigned char notes[128]={0};
    for(int i=0;i<VS_TAKE_SLOTS;i++){
        VSTakeInfo q;
        if(n-at<sizeof q)return 0;
        memcpy(&q,p+at,sizeof q);at+=sizeof q;
        if(q.note>=128||notes[q.note]||q.count>VS_TAKE_POINTS)return 0;
        notes[q.note]=1;
        if(!q.count)continue;
        if(q.count<2||q.slot>=VS_SLOTS||!q.source||q.rate<8000||q.rate>192000||
           q.hop<(q.rate+499)/1000||q.hop>(q.rate+500)/1000||q.span<4||q.span>SR*MAX_SECONDS||
           q.count>(n-at)/sizeof(VSTakePoint))return 0;
        for(unsigned j=0;j<q.count;j++){
            VSTakePoint v;memcpy(&v,p+at,sizeof v);at+=sizeof v;
            if(!isfinite(v.at)||v.at<0.f||v.at>(float)q.span||!isfinite(v.step)||
               fabsf(v.step)>32.f||!isfinite(v.gain)||v.gain<0.f||v.gain>1.01f||v.flags>7)return 0;
        }
    }
    return at==n;
}
#include "strip.h"
void vs_auto_state(const void*inst,VSScratchState*out){
    const deck_t*d=inst;
    *out=(VSScratchState){
        .grab=d->live_grab_id,
        .held=d->platter.xy&&d->platter.held&&!d->replay_grab&&!d->pattern&&!d->hold_cue,
        .motor=d->motor,.carry=d->carry_active&&d->carry_touch,.start=d->live_grab_start,.rate=vs_hand_rate(&d->hand,clock_seconds(d)),
        .lift=d->platter.xy?d->platter.xy_release_rps:0.,.fader=d->crossfade
    };
}
void vs_auto_apply(void*inst,const float in[VS_AUTO_COUNT],unsigned mask){
    deck_t*d=inst;
    if(d->platter.held&&!d->replay_grab)return; /* live always wins */
    if(mask&VS_AUTO_BIT(VS_AUTO_GRAB)){
        const int grab=in[VS_AUTO_GRAB]>.5f;
        if(grab&&!d->replay_grab){
            if(d->pattern||d->hold_cue||!d->slots[d->slot])return;
            seek_sample(d,in[VS_AUTO_START]);
            d->motor=in[VS_AUTO_MOTOR]>.5f;
            d->touch=0;
            d->platter.held=d->platter.xy=d->replay_grab=1;
            d->speed=0.;
            d->quantum=0;
        }else if(!grab&&d->replay_grab){
            d->replay_grab=0;
            vs_platter_end(&d->platter);
            d->platter.xy_release_rps=(in[VS_AUTO_LIFT]-.5)*12.;
            d->quantum=0;
        }
    }
    if(d->replay_grab&&(mask&VS_AUTO_BIT(VS_AUTO_MOTOR)))d->motor=in[VS_AUTO_MOTOR]>.5f;
    if(d->replay_grab && (mask&(VS_AUTO_BIT(VS_AUTO_RATE)|VS_AUTO_BIT(VS_AUTO_GRAB)))){
        const double next=(in[VS_AUTO_RATE]-.5)*12.;
        if(next!=d->replay_rate){
            if(next*d->speed<0.)d->speed=0.;
            d->replay_rate=next;
            d->quantum=0;
        }
    }
    /* A platter grab may carry a copy of the current fader. It must not
       interrupt an in-flight slide or swallow its imminent Snap Open. */
    if((mask&VS_AUTO_BIT(VS_AUTO_FADER))||
       (d->replay_grab && (mask&VS_AUTO_BIT(VS_AUTO_GRAB)) &&
        in[VS_AUTO_FADER]!=d->crossfade))
        strip_external(d,in[VS_AUTO_FADER]);
}
static void platter_move(deck_t *d,float angle);
/* MIDI performance mapping. CCs represent continuous gestures, not just
 * presets: an MPC instrument track can record/replay them. The bridge also
 * respects each VstMidiEvent's deltaFrames within its audio block. */
/* A release must still get through a saturated host MIDI queue. */
int vs_cut_release(void*inst,const unsigned char*m){
    deck_t*d=inst;
    int kind=m[0]&0xf0;
    if(kind==0xb0)return (m[1]==22&&m[2]<64)||
        (m[0]==0xbf&&m[1]==119&&m[2]<64)||
        m[1]==120||m[1]==121||m[1]==123;
    if(kind!=0x80&&(kind!=0x90||m[2]!=0))return 0;
    return d->strip.phase||strip_range(&d->strip,(m[0]&15)+1,m[1])||m[1]==d->bank_a_note[12]||(d->cut_note_custom&&m[1]==d->cut_note);
}
static void clear_cuts(deck_t*d){
    d->a13_down=d->cut_pad=0;
    d->midi_cut_revision++;
}
enum { BEND_OFF, BEND_FADER, BEND_NUDGE };
static const char *const bend_names[]={"Off","Pitch Fader","Pitch Nudge"};
static inline float deck_pitch_target(const deck_t *d){
    /* A nudge is relative to the current deck/automation position.
       Retain the unclipped base even if a nudge hits a speed limit. */
    if(!d->bend_delta||d->bend_mode==BEND_OFF)return d->pitch;
    const float range=d->pitch_range?16.f:8.f;
    const float x=d->bend_delta/(d->bend_delta<0?8192.f:8191.f);
    if(d->bend_mode==BEND_FADER)return x*range;
    return clampf(clampf(d->pitch,-range,range)+x*2.f,-range,range);
}
void vs_release_controllers(void *inst){ ((deck_t*)inst)->bend_delta=0;strip_abort(inst); }
void vs_deck_set_pitch(void *inst,float percent);
static void deck_midi(void *inst,const uint8_t *m,int len){
    deck_t*d=(deck_t*)inst;if(!d||len<3)return;
    const unsigned kind=m[0]&0xf0;
    /* The MPC records the original pitch bend on the keyboard input.
       Learned controller bindings were already handled by the bridge.
       Never mirror playback or the moving thumb to Scratch Capture. */
    if(kind==0xe0){
        if(d->bend_mode!=BEND_OFF){
            d->bend_delta=((int)(m[2]&127u)<<7)+(int)(m[1]&127u)-8192;
            if(d->bend_mode==BEND_FADER)d->pitch=0.f;
        }
        return;
    }
    if(kind==0xb0){
        const float t=(float)m[2]/127.f;
        switch(m[1]){
            case 1: /* mod wheel is assignable; CC2 always stays a crossfader. */
                if(d->modwheel_mode)strip_external(d,t);
                else {d->scratch=t*8.f-4.f;d->scratch_control=1;d->last_scratch_frame=d->audio_clock;}
                break;
            case 2: strip_external(d,t);break;                /* cut/mix */
            case 3: d->touch=m[2]>=64;                   /* vinyl grab/release */
                    if(!d->touch){if(d->raw_held)clear_grip(d);else vs_platter_end(&d->platter);d->scratch_control=0;}
                    break;
            case 4: trigger_pattern(d,(m[2]*8)/128);break; /* legacy one-shot select */
            case 19: d->modwheel_mode=(m[2]>=64);
                if(d->modwheel_mode){d->scratch_control=0;}
                break; /* mod-wheel assignment */
            case 20: { /* Rising edge starts one scratch; release just rearms. */
                int down=m[2]>=64;
                if(down&&!d->cc_pad_down&&d->midi_pattern_selected)
                    trigger_pattern(d,d->midi_pattern_selected);
                d->cc_pad_down=down;
                break;
            }
            case 21: d->midi_pattern_selected=1+(m[2]*13)/128;break; /* 1..13 */
            case 120: case 123: clear_cuts(d);d->bend_delta=0;strip_abort(d);break;
            case 121: d->bend_delta=0;strip_abort(d);break;
            case 22: d->cut_pad=m[2]>=64;break; /* optional MIDI CC cut gate */
            case 23: platter_move(d,(float)m[2]/128.f);break; /* full circle, wraps back to 0 */
            case 24: seek_sample(d,t);break; /* absolute sample head, not velocity */
            case 5: d->rpm=(m[2]*3)/128;break;           /* 33/45/78 */
            case 6: d->motor=m[2]>=64;
                    if(!d->motor){strip_abort(d);trigger_pattern(d,0);d->bend_delta=0;}
                    break; /* motor */
            case 7: if(m[2]>=64)cue_jump(d,0);break; /* main cue */
            case 12: cue_hold(d,m[2]>=64);break;           /* HOLD CUE (on/off gate) */
            case 13: if(m[2]>=64)cue_store(d,0);break;   /* SET CUE */
            case 14: d->hot_store=m[2]>=64;break;        /* HOT STORE arm */
            case 15: if(m[2]>=64)hot_trigger(d,1);break;
            case 16: if(m[2]>=64)hot_trigger(d,2);break;
            case 17: if(m[2]>=64)hot_trigger(d,3);break;
            case 18: if(m[2]>=64)hot_trigger(d,4);break;
            case 8: vs_deck_set_pitch(d,t*32.f-16.f);break;          /* pitch -16..+16% */
            case 9: d->hamster=m[2]>=64;break;
            case 10:d->curve=m[2]>=64?1:0;break;
            case 11:d->pitch_range=m[2]>=64;break;
            default:break;
        }
    }else if(kind==0x80 || kind==0x90){
        const int number=(int)m[1], down=(kind==0x90 && m[2]!=0);
        if(number<0 || number>127)return;
        d->last_midi_note=number;
        d->last_midi_channel=(m[0]&0x0f)+1;
        d->last_midi_velocity=(int)m[2];
        d->last_midi_down=down;
        if(!down&&number==d->bank_a_note[12])d->a13_down=0;
        if(d->map_mode){if(down)map_hit(d,number);return;}
        if(d->learning){
            if(down){
                int b=d->learning-1;
                d->conflict=occupied(d,b,number)||memchr(d->stage,number,d->step);
                if(!d->conflict){
                    d->stage[d->step++]=(unsigned char)number;
                    if(d->step==16){
                        memcpy(d->extra[b],d->stage,16);d->enabled[b]=1;d->learning=0;
                    }
                }
            }
            d->bank_a_revision++;return;
        }
        if(d->b_learning){
            if(down){
                int clash=memchr(d->bank_a_note,number,16)!=NULL ||
                    memchr(d->b_stage,number,d->b_next)!=NULL ||
                    (d->cut_note_custom&&number==d->cut_note);
                d->b_conflict=clash;
                if(!clash){
                    d->b_stage[d->b_next++]=(unsigned char)number;
                    if(d->b_next==16){
                        memcpy(d->b_note,d->b_stage,16);d->b_custom=1;d->b_learning=0;
                    }
                }
                d->bank_a_revision++;
            }
            return;
        }
        /* Dedicated CUT learn needs only one free MIDI note. Unlike the full
         * 16-pad map it works without completing Bank A calibration. */
        if(d->cut_learn_active){
            if(down){
                int conflict=memchr(d->b_note,number,16)!=NULL;
                for(int i=0;i<16;i++)
                        if(d->bank_a_note[i]==number)conflict=1;
                d->cut_learn_conflict=conflict;
                if(!conflict){
                    d->cut_note=number;
                    d->cut_note_custom=1;
                    d->cut_learn_active=0;
                    d->cut_pad=0; /* calibration must never mute output */
                }
                d->midi_cut_revision++;
            }
            return;
        }
        /* Learned CUT note overrides default mapping and sample-slot aliases.
         * Note-on with velocity 0 is a genuine release. All MIDI channels
         * are accepted (Key 37 can transmit on different channels). */
        if(!d->bank_a_learn_active && d->cut_note_custom && number==d->cut_note && number!=d->bank_a_note[12]){
            d->cut_pad=down;
            d->midi_cut_revision++;
            return;
        }
        /* Learn is an intentional calibration, not a performance: do not
         * scratch, cue or change samples while collecting the sixteen pads. */
        if(d->bank_a_learn_active){
            if(down){
                int duplicate=0;
                for(int i=0;i<d->bank_a_learn_next;i++)
                    if(d->bank_a_candidate[i]==number)duplicate=1;
                d->bank_a_last_note=number;
                d->bank_a_duplicate=duplicate;
                if(!duplicate){
                    d->bank_a_candidate[d->bank_a_learn_next++]=(unsigned char)number;
                    if(d->bank_a_learn_next==16){
                        memcpy(d->bank_a_note,d->bank_a_candidate,16);
                        d->bank_a_custom=1;
                        if(d->cut_note_custom&&memchr(d->bank_a_note,d->cut_note,16)){
                            d->cut_note_custom=0;d->cut_pad=0;
                        }
                        d->bank_a_learn_active=0;
                        d->bank_a_learn_next=16;
                    }
                }
                d->bank_a_revision++;
            }
            return;
        }
        /* The plugin receives MIDI notes, not physical pad identifiers. The
         * learned mapping is authoritative; no simultaneous chromatic or
         * legacy aliases when custom map is active. This avoids phantom
         * triggers from the Key 37 Notes scale and keyboard. */
        int pad=-1;
        for(int i=0;i<16;i++)if(d->bank_a_note[i]==number){pad=i;break;}
        if(pad==12){d->a13_down=down;d->midi_cut_revision++;return;}
        if(pad>=0){
            if(down){
                if(pad<8)hot_trigger(d,pad+1);
                else trigger_pattern(d,pad-7);
            }
            return;
        }
        for(int i=0;i<16;i++)if(d->b_note[i]==number){
            if(down)trigger_pattern(d,b_pattern[i]);
            return;
        }
        int ext=extra_pad(d,number);
        if(ext>=0){if(down)trigger_pattern(d,24+ext);return;}
        if(down && ((number>=60&&number<=63)||number>=88)){
            int notes[8];hot_midi_notes(d,notes);
            for(int i=0;i<8;i++)if(number==notes[i]){hot_trigger(d,i+1);return;}
        }
        /* Original non-Bank-A keyboard shortcuts for backwards compatibility
         * until a new MIDI map is learned. */
        if(!d->bank_a_custom && number==56){cue_hold(d,down);return;}
        if(!d->bank_a_custom && number>=64&&number<=76){
            if(down)trigger_pattern(d,number-63);
            return;
        }
        if(!down)return;
        if(number>=80&&number<=87){
            if(number-80!=d->base_slot)keep_marks(d);
            d->base_slot=d->slot=number-80;d->wave_revision++;
            d->head=0;align_record(d);d->phase=0.;reset_voice(d);clear_grip(d);
        }
    }
}
static void midi(void *inst,const uint8_t *m,int len){
    deck_t*d=inst;
    int mapping=d && strip_mapping(d);
    deck_midi(inst,m,len);
    if(mapping && !strip_mapping(d))strip_recheck(d);
}
static const char *const patterns[]={"Manual","Baby","Forward","Chirp","Transform","Flare","Crab","Tear"};
static const char *const extended_patterns[]={"Manual","Baby","Forward","Chirp","Transform","Flare","Crab","Tear",
  "Stab","Reverse Stab","2Click Flare","Orbit","Boomerang","Scribble","3Click Flare","Double Chirp","Chirp Flare","Delayed Flare",
  "Double Tear","Crab Orbit","Triplet Chop","Autobahn Mix","Chirp Orbit","Stab Tear Flare",
  "Double Punch", "Pullback Tear", "Swing Chirps", "Split Return", "Crab Return", "Triplet Rise", "Swing Orbit", "Stutter Flare", "Chirp Mirror", "Reverse Crab", "Scribble Drag", "Stop Time", "Swing Doubles", "Flare Ladder", "Reverse Drag", "Stab Finish", "Autobahn Relay", "Triplet Orbit", "Scribble Switch", "Crab Counter", "Five Over Four", "Stutter Weave", "Flare Cascade", "Reverse Ladder", "Speed Break", "Orbit Exchange", "Drag to Sprint", "Cross Rhythm", "Cut Conversation", "Double Time", "Backspin Relay", "Grand Finale"};
#define EXT_PATTERNS 14
static const char *const curves[]={"Sharp","Smooth"};
static const char *const onoff[]={"Off","On"};
static const char *const rpms[]={"33","45","78"};
/* MIDI/automation angle gestures keep their existing WAV-following display. */
static void platter_move(deck_t *d,float angle){
    if(!isfinite(angle))return;
    if(d->platter.xy)clear_grip(d);
    vs_platter_move(&d->platter,vs_turn_wrap(angle),d->head,clock_seconds(d),d->touch,d->motor);
    d->platter.xy=0;
    if(d->platter.held)d->wave_control=d->wave_seek_seen=d->scratch_control=0;
}
static void apply_xy_motion(deck_t*d,double motion,double dt,int grab,int geometry_reset){
    if(!d->platter.held)return;
    d->platter.xy=1;
    d->wave_control=d->wave_seek_seen=d->scratch_control=0;
    /* Angle unwrapping gives us signed deltas, not a position to repay. */
    d->platter.turns=0.;
    if(grab){
        d->live_grab_id++;
        d->live_grab_start=sample_position(d);
    }
    if(grab||geometry_reset){
        d->hand=(VSHandVelocity){0};
        d->speed=0.;
        d->quantum=0;
    }else if(vs_hand_update(&d->hand,motion*(.2+.8*(d->studio.m.sensitivity/.8f)),dt,clock_seconds(d))){
        if(d->speed*d->hand.rate<0.)d->speed=0.;
        d->quantum=0;
    }
}
/* X and Y arrive as separate VST writes. Briefly wait on a lone center
 * write so a split lift reset cannot masquerade as a large angular flick. */
static void apply_pending_xy(deck_t *d){
    if(!d->xy_pending)return;
    if(d->dj_held){d->xy_pending=0;return;}
    if(d->wave_held){
        if(fabsf(d->touch_x-.5f)<.001f&&fabsf(d->touch_y-.5f)<.001f){d->xy_pending=0;return;}
        clear_grip(d); /* platter owns a new non-neutral touch */
    }
    const double now=clock_seconds(d);
    const int x_center=fabsf(d->touch_x-.5f)<.001f, y_center=fabsf(d->touch_y-.5f)<.001f;
    if(d->platter.held && now-d->xy_at<.010 &&
       ((d->xy_pending==1 && x_center && !y_center) ||
        (d->xy_pending==2 && y_center && !x_center)))return;
    d->xy_pending=0;
    if(d->replay_grab){
        if(x_center&&y_center)return;
        clear_grip(d); /* touching the screen takes over a replay */
    }
    const double dt=now-d->platter.last;
    const int grab=!d->platter.held||!d->platter.xy||
        (!d->touch&&dt>vs_platter_idle_limit(d->motor));
    const int old_rebase=d->platter.rebase;
    const double motion=vs_platter_xy(&d->platter,d->touch_x,d->touch_y,d->head,now,d->touch,d->motor);
    apply_xy_motion(d,motion,dt,grab,old_rebase||d->platter.rebase);
}
/* Linear deck waveform gesture. Horizontal drag is relative, not a file seek.
 * Y's default (zero) is the reset-on-lift indicator; X defaults to midpoint.
 * Both axes are independent VST writes, so suppress a split midpoint reset.
 * All hand motion/release uses the existing SC1000 velocity and MIDI capture. */
static void wave_touch_end(deck_t*d,int coast){
    if(d->wave_held&&d->platter.held){
        double now=clock_seconds(d),rate=coast?vs_platter_xy_flick(&d->platter,now):0.;
        vs_platter_end(&d->platter);d->platter.last=d->platter.last_motion=now;
        d->platter.xy_release_rps=rate;d->quantum=0;
    }
    d->wave_held=0;
}
static void apply_pending_wave_touch(deck_t*d){
    if(!d->wave_pending)return;
    double now=clock_seconds(d);
    if(d->wave_touch_y<=.0001f){
        /* X and Y reset may arrive in either order. Never apply reset as motion. */
        if(d->wave_pending==1&&now-d->wave_at<.010)return;
        d->wave_pending=0;wave_touch_end(d,1);return;
    }
    if(d->wave_pending==1&&fabsf(d->wave_touch_x-.5f)<.0001f&&now-d->wave_at<.010)return;
    if(!d->wave_held&&d->wave_pending==2&&now-d->wave_at<.010)return;
    int pending=d->wave_pending;d->wave_pending=0;
    if(d->pattern||d->hold_cue||d->touch||d->raw_held||d->dj_held||
       (d->platter.held&&!d->replay_grab&&!d->wave_held))return;
    if(!d->wave_held||!d->platter.held){
        if(!d->slots[d->slot]||!d->slots[d->slot]->data)return;
        float x=d->wave_touch_x,y=d->wave_touch_y;
        clear_grip(d);d->wave_touch_x=x;d->wave_touch_y=y;
        vs_platter_move(&d->platter,0.,d->head,now,1,d->motor);
        d->wave_held=1;d->wave_last_x=x;apply_xy_motion(d,0.,0.,1,0);return;
    }
    if(!(pending&1))return; /* vertical movement is not scratch motion */
    double delta=(d->wave_touch_x-d->wave_last_x)*(.8); /* 1.44s at 33 1/3 */
    d->wave_last_x=d->wave_touch_x;
    if(fabs(delta)<.00001)return;
    double dt=fmax(.004,now-d->platter.last);
    d->platter.angle=vs_turn_wrap(d->platter.angle+delta);
    d->platter.last=d->platter.last_motion=now;
    vs_platter_stroke(&d->platter,delta,.4,now,dt);
    apply_xy_motion(d,delta,dt,0,0);
}
void vs_raw_platter(void *inst,int event,double x,double y,double t){
    deck_t*d=inst;
    if(event==VS_RT_DOWN){
        /* Keep performance pads and HOLD CUE at their existing priority. */
        if(d->pattern||d->hold_cue||d->touch)return;
        const double angle=vs_turn_wrap(atan2(y-.5,x-.5)/VS_TAU);
        clear_grip(d);
        vs_platter_move(&d->platter,angle,d->head,t,1,d->motor);
        d->raw_held=1;
        apply_xy_motion(d,0.,0.,1,0);
        return;
    }
    if(!d->raw_held||!d->platter.held)return;
    if(event==VS_RT_REBASE){
        d->platter.rebase=1;
        vs_platter_clear_stroke(&d->platter);
    }
    if(event==VS_RT_MOVE||event==VS_RT_REBASE){
        const double dx=x-.5,dy=y-.5;
        if(dx*dx+dy*dy<.0121){
            d->platter.rebase=1;
            d->platter.last=t;
            d->platter.flick_rps=0.;
            d->platter.same_direction=0;
            vs_platter_clear_stroke(&d->platter);
            apply_xy_motion(d,0.,0.,0,1);
        }else if(t>=d->platter.last){
            const int old_rebase=d->platter.rebase;
            const double angle=vs_turn_wrap(atan2(dy,dx)/VS_TAU);
            const double dt=t-d->platter.last;
            const double motion=vs_platter_move(&d->platter,angle,d->head,t,1,d->motor);
            vs_platter_stroke(&d->platter,motion,hypot(dx,dy),t,dt);
            apply_xy_motion(d,motion,dt,0,old_rebase);
        }
    }
    if(event==VS_RT_UP||event==VS_RT_CANCEL){
        const double rate=event==VS_RT_UP?vs_platter_xy_flick(&d->platter,t):0.;
        const double now=clock_seconds(d);
        vs_platter_end(&d->platter);
        /* Carry measured event-time speed into the audio time domain.
         * Never subtract an evdev uptime timestamp from the audio clock. */
        d->platter.last=d->platter.last_motion=now;
        d->platter.xy_release_rps=rate;
        d->raw_held=0;
        d->quantum=0;
    }
}
float vs_deck_pitch(const void *inst){
    return ((const deck_t*)inst)->pitch;
}
void vs_deck_set_pitch(void *inst,float percent){
    deck_t*d=inst;
    d->pitch=clampf(percent,-16.f,16.f);
    if(d->bend_mode==BEND_FADER)d->bend_delta=0;
}
void vs_dj_fader(void*inst,double position){
    strip_external(inst,clampf((float)position,0,1));
}
/* External MIDI uses the same signed velocity and release evidence as raw touch. */
int vs_dj_grab(void *inst){
    deck_t*d=inst;if(d->pattern||d->hold_cue||d->touch||d->raw_held)return 0;
    if(d->dj_held)return 1;
    clear_grip(d);double now=clock_seconds(d);
    vs_platter_move(&d->platter,0.,d->head,now,1,d->motor);
    d->dj_held=1;apply_xy_motion(d,0.,0.,1,0);return 1;
}
void vs_dj_delta(void*inst,double delta){
    deck_t*d=inst;if(!d->dj_held||!d->platter.held||!isfinite(delta))return;
    if(delta==0.)return;
    delta=fmax(-.49,fmin(.49,delta));
    double now=clock_seconds(d),dt=now-d->platter.last;
    /* Multiple MIDI ticks can have the same VST block offset. Bound the
     * measured interval like the raw platter, without carrying position debt. */
    dt=fmax(.004,dt);
    d->platter.angle=vs_turn_wrap(d->platter.angle+delta);d->platter.last=now;
    d->platter.last_motion=now;
    vs_platter_stroke(&d->platter,delta,.4,now,dt);
    apply_xy_motion(d,delta,dt,0,0);
}
void vs_dj_release(void*inst,int coast){
    deck_t*d=inst;if(!d->dj_held)return;
    double now=clock_seconds(d);double rate=coast?vs_platter_xy_flick(&d->platter,now):0.;
    vs_platter_end(&d->platter);d->platter.last=d->platter.last_motion=now;
    d->platter.xy_release_rps=rate;d->dj_held=0;d->quantum=0;
}
#include "five_controls.h"
#include "five_files.h"
static void set_param(void*inst,const char*k,const char*v){
    deck_t*d=(deck_t*)inst;if(!d||!k||!v)return;
    if(!strcmp(k,"dj5_strip_mode")){
        Strip *s=&d->strip;int next=choose(v,strip_names,3,s->mode);
        if(next && (!s->channel || strip_conflict(d)))next=STRIP_OFF;
        if(!next)strip_abort(d);
        else if(next==STRIP_HOLD)s->release_at=0.;
        s->mode=next;d->studio.revision++;
        return;
    }
    if(!strcmp(k,"dj5_strip_learn")||!strcmp(k,"dj5_strip_cancel")){
        if(atof(v)>.5){
            strip_abort(d);
            if(!strcmp(k,"dj5_strip_learn")){
                if(strip_mapping(d))map_cancel(d);
                d->strip.phase=STRIP_FIRST;d->strip.retry=0;
                d->strip.setup_end=d->audio_clock+30.*d->host_rate;
            }
            d->studio.revision++;
        }
        return;
    }
    if(!strcmp(k,"dj5_reset") && atof(v)>.5){
        strip_abort(d);d->strip.mode=STRIP_OFF;
    }
    if(!strcmp(k,"dj5_bend_mode")){
        int next=choose(v,bend_names,3,d->bend_mode);
        if(next!=d->bend_mode){d->bend_mode=next;d->bend_delta=0;d->studio.revision++;}
        return;
    }
    if(!strncmp(k,"dj5_",4)){five_set(d,k+4,strtof(v,NULL));return;}
    if(!strcmp(k,"link_toggle")){
        if(!strcmp(v,"On")||!strcmp(v,"1")){
            d->bypass=!d->bypass;d->bank_a_revision++;
            if(d->bypass)switch_deck(d,d->base_slot);
        }
        return;
    }
    if(!strncmp(k,"link_set",8)||!strncmp(k,"link_del",8)){
        if(k[8]>='1'&&k[8]<='8'&&!k[9]&&(!strcmp(v,"On")||!strcmp(v,"1")))
            vs_browser_set(d->browser,k[5]=='s'?"assign_audio":"unlink_audio","On",8+k[8]-'1');
        return;
    }
    if((!strcmp(v,"On")||!strcmp(v,"1")) &&
       (!strncmp(k,"map_",4) || !strncmp(k,"bank_",5) || !strncmp(k,"cut_learn_",10)) &&
       (strstr(k,"_start") || !strncmp(k,"map_",4)))
        strip_abort(d);
    if(!strncmp(k,"map_",4)){
        if(!strcmp(v,"On")||!strcmp(v,"1"))map_command(d,k);
        return;
    }
    if((strstr(k,"_start")||strstr(k,"_learn"))&&!strcmp(v,"On")&&d->map_mode)map_cancel(d);
    /* The same plain momentary-button widget as the Key 37's proven TEST TAP
     * drives each technique. The touch gesture-end modifier is NOT trusted.
     * One tap starts a continuously looping pattern; tap again / MANUAL stops.
     * True hold-to-perform remains supported by MIDI Note On/Off and CC20,
     * and has a separately isolated touchscreen experiment on TEST. */
    if(!strncmp(k,"bank_c_",7)||!strncmp(k,"bank_d_",7)||!strncmp(k,"bank_e_",7)||!strncmp(k,"bank_f_",7)){
        if(!strcmp(v,"On")||!strcmp(v,"1")){
            int b=k[5]-'c';const char*action=k+7;
            d->learning=0;d->step=d->conflict=0;
            if(!strcmp(action,"start")){
                d->learning=b+1;d->b_learning=d->cut_learn_active=d->bank_a_learn_active=0;
                d->last_midi_note=-1;
            }else if(!strcmp(action,"off"))d->enabled[b]=0;
            else if(b<2&&!strcmp(action,"preset")){
                static const unsigned char maps[2][16]={
                    {79,81,83,84,86,88,89,91,93,95,96,98,100,101,103,105},
                    {108,109,110,111,112,113,114,115,116,117,118,119,120,121,122,123}};
                for(int i=0;i<16;i++)if(occupied(d,b,maps[b][i]))d->conflict=b+1;
                if(!d->conflict){memcpy(d->extra[b],maps[b],16);d->enabled[b]=1;}
            }
            d->bank_a_revision++;strip_recheck(d);
        }
        return;
    }
    if(!strncmp(k,"bank_b_",7)){
        if(!strcmp(v,"On")||!strcmp(v,"1")){
            d->learning=0;d->b_learning=!strcmp(k,"bank_b_start");d->b_next=d->b_conflict=0;
            if(d->b_learning){d->bank_a_learn_active=d->cut_learn_active=0;}
            if(!strcmp(k,"bank_b_reset")){memcpy(d->b_note,default_b,16);d->b_custom=0;strip_recheck(d);}
            d->bank_a_revision++;
        }
        return;
    }
    if(!strcmp(k,"cut_learn_start")){
        if(!strcmp(v,"On")||!strcmp(v,"1")){
            d->learning=0;d->b_learning=0;d->cut_learn_active=1;
            d->cut_learn_conflict=0;
            d->bank_a_learn_active=0; /* never run both learn modes */
            d->cut_pad=0;
            d->midi_cut_revision++;
        }
        return;
    }
    if(!strcmp(k,"cut_learn_cancel")){
        if(!strcmp(v,"On")||!strcmp(v,"1")){
            d->cut_learn_active=0;
            d->cut_learn_conflict=0;
            d->midi_cut_revision++;
        }
        return;
    }
    if(!strcmp(k,"cut_learn_reset")){
        if(!strcmp(v,"On")||!strcmp(v,"1")){
            d->cut_learn_active=0;
            d->cut_note_custom=0;strip_recheck(d);
            d->cut_pad=0;
            d->cut_learn_conflict=0;
            d->midi_cut_revision++;
        }
        return;
    }
    if(!strcmp(k,"bank_a_learn_start")){
        if(!strcmp(v,"On")||!strcmp(v,"1")){
            d->cut_learn_active=0;
            d->learning=0;d->b_learning=0;d->a13_down=0;d->bank_a_learn_active=1;d->bank_a_learn_next=0;
            d->bank_a_last_note=-1;d->bank_a_duplicate=0;
            memset(d->bank_a_candidate,255,sizeof(d->bank_a_candidate));
            d->bank_a_revision++;
        }
        return;
    }
    if(!strcmp(k,"bank_a_learn_cancel")){
        if(!strcmp(v,"On")||!strcmp(v,"1")){
            d->bank_a_learn_active=0;d->bank_a_learn_next=0;
            d->bank_a_duplicate=0;d->bank_a_revision++;
        }
        return;
    }
    if(!strcmp(k,"bank_a_reset")){
        if(!strcmp(v,"On")||!strcmp(v,"1")){
            d->a13_down=0;d->bank_a_learn_active=0;d->bank_a_custom=0;
            d->bank_a_learn_next=0;d->bank_a_duplicate=0;
            memcpy(d->bank_a_note,kDefaultBankANotes,sizeof d->bank_a_note);
            d->bank_a_revision++;strip_recheck(d);
        }
        return;
    }
    if(!strncmp(k,"pattern_tap",11)){
        char *end=NULL;long which=strtol(k+11,&end,10);
        if(end && !*end && which>=0 && which<=87 && (!strcmp(v,"On")||!strcmp(v,"1")))
            {if(which==0)stop_custom(&d->studio);trigger_pattern(d,(int)which);}
        return;
    }
    /* Preserve old automation IDs. The low edge only rearms the next press. */
    if(!strncmp(k,"pattern_hold",12)){
        char *end=NULL;long which=strtol(k+12,&end,10);
        if(end && !*end && which>=1 && which<=13){
            const unsigned mask=1u<<(which-1);
            if(!strcmp(v,"On")||!strcmp(v,"1")){
                if(!(d->legacy_pad_gates&mask))trigger_pattern(d,(int)which);
                d->legacy_pad_gates|=mask;
            }else d->legacy_pad_gates&=~mask;
        }
        return;
    }
    if(!strncmp(k,"browse_quick",12)){
        char *end=NULL;long row=strtol(k+12,&end,10);
        if(end&&!*end&&row>=1&&row<=6&&(!strcmp(v,"On")||!strcmp(v,"1"))){
            char key[32];snprintf(key,sizeof(key),"browse_quick%ld",row);
            vs_browser_set(d->browser,key,"1",d->base_slot);
        }
        return;
    }
    if(!strncmp(k,"browse_pick",11)){
        char *end=NULL;long row=strtol(k+11,&end,10);
        if(end && !*end && row>=1 && row<=6 && (!strcmp(v,"On")||!strcmp(v,"1"))){
            char key[32];snprintf(key,sizeof(key),"browse_row%ld",row);
            vs_browser_set(d->browser,key,"1",d->base_slot);
        }
        return;
    }
    if(!strcmp(k,"set_cue")){if(!strcmp(v,"On")||!strcmp(v,"1"))cue_store(d,0);return;}
    if(!strcmp(k,"hold_cue")){cue_hold(d,!strcmp(v,"On")||!strcmp(v,"1"));return;}
    if(!strcmp(k,"cut_pad")){d->cut_pad=!strcmp(v,"On")||!strcmp(v,"1");return;}
    if(!strcmp(k,"hot_store")){d->hot_store=!strcmp(v,"On")||!strcmp(v,"1");return;}
    if(!strncmp(k,"hot_cue",7)){
        char*end=NULL;long which=strtol(k+7,&end,10);
        if(end&&!*end&&which>=1&&which<=8&&(!strcmp(v,"On")||!strcmp(v,"1")))hot_trigger(d,(int)which);
        return;
    }
    if(!strcmp(k,"deck_play")){
        if(!strcmp(v,"On")||!strcmp(v,"1")){
            d->motor=1;
        }
        return;
    }
    if(!strcmp(k,"deck_stop")) {if(!strcmp(v,"On")||!strcmp(v,"1")){
        clear_cuts(d);d->bend_delta=0;strip_abort(d);
        stop_custom(&d->studio);d->studio.fx=0;d->studio.revision++;
        d->motor=0;trigger_pattern(d,0);
        clear_grip(d);d->touch=0;}return;}
    if(!strcmp(k,"test_tap")) {if(!strcmp(v,"On")||!strcmp(v,"1"))d->test_taps++;return;}
    if((!strcmp(k,"browse_load")||!strcmp(k,"browse_audition_stop")) &&
        (!strcmp(v,"On")||atof(v)>.5))atomic_store_explicit(&d->cancel_audition,1,memory_order_release);
    if(vs_browser_set(d->browser,k,v,d->base_slot))return;
    if(!strcmp(k,"bank_number")){int num=atoi(v);if(num>=1&&num<=16)d->bank_number=num;return;}
    if(!strcmp(k,"bank_save")){if(!strcmp(v,"On")||!strcmp(v,"1")){
        d->active_bank=d->bank_number;vs_browser_save_bank(d->browser,d->bank_number);
    }return;}
    if(!strcmp(k,"bank_load")){if(!strcmp(v,"On")||!strcmp(v,"1")){
        d->active_bank=d->bank_number;vs_browser_load_bank(d->browser,d->bank_number);
    }return;}
    if(!strcmp(k,"slot")) {int newslot=atoi(v)-1;if(newslot>=0&&newslot<8){
        if(newslot!=d->base_slot)keep_marks(d);
        d->base_slot=newslot;
        if(d->slot>=8)switch_deck(d,newslot);
        if(newslot!=d->slot)d->wave_revision++;
        if(newslot!=d->slot){d->slot=newslot;d->head=0;align_record(d);reset_voice(d);clear_grip(d);}
    }}
    else if(!strcmp(k,"pattern")){int newpat=choose(v,patterns,8,d->pattern<8?d->pattern:0);
        if(newpat!=d->pattern)trigger_pattern(d,newpat);}
    else if(!strcmp(k,"pattern_ext")){int newpat=choose(v,extended_patterns,EXT_PATTERNS,0);
        if(newpat!=d->pattern)trigger_pattern(d,newpat);}
    else if(!strcmp(k,"modwheel_mode")){
        d->modwheel_mode=(!strcmp(v,"Crossfader"));
        if(d->modwheel_mode)d->scratch_control=0;
    }
    else if(!strcmp(k,"curve"))d->curve=choose(v,curves,2,d->curve);
    else if(!strcmp(k,"cut_in"))d->cut_in=clampf(strtof(v,NULL)/100.f,.005f,.20f);
    else if(!strcmp(k,"hamster"))d->hamster=choose(v,onoff,2,d->hamster);
    else if(!strcmp(k,"motor")){d->motor=choose(v,onoff,2,d->motor);
        if(!d->motor){strip_abort(d);d->bend_delta=0;trigger_pattern(d,0);}}
    else if(!strcmp(k,"touch")) {
        d->touch=choose(v,onoff,2,d->touch);
        /* Explicit GRAB holds manual velocity. Releasing restores the motor. */
        if(!d->touch){if(d->raw_held)clear_grip(d);else vs_platter_end(&d->platter);d->scratch_control=0;}
    }
    else if(!strcmp(k,"rpm"))d->rpm=choose(v,rpms,3,d->rpm);
    else if(!strcmp(k,"pitch_range"))d->pitch_range=(!strcmp(v,"16"));
    else if(!strcmp(k,"pitch_reset")&&(!strcmp(v,"On")||!strcmp(v,"1"))){d->pitch=0;d->bend_delta=0;}
    else if(!strcmp(k,"pitch"))vs_deck_set_pitch(d,strtof(v,NULL));
    else if(!strcmp(k,"scratch")){
        float before=d->scratch;
        d->scratch=clampf(strtof(v,NULL),-4,4);
        /* Project restore/initial host write of neutral zero is not a finger
         * gesture; otherwise the deck pauses for 150 ms after every load. */
        if(fabsf(before)>.001f || fabsf(d->scratch)>.001f){
            d->scratch_control=1;d->last_scratch_frame=d->audio_clock;
        }
    }
    else if(!strcmp(k,"fader"))vs_dj_fader(d,strtof(v,NULL)/100.f);
    else if(!strcmp(k,"tempo")){d->studio.manual=clampf(strtof(v,NULL),40,240);if(!d->studio.synced)d->bpm=d->studio.manual;d->studio.revision++;}
    else if(!strcmp(k,"lfo_bpm")) {float b=strtof(v,NULL);if(b>=30&&b<=300)d->bpm=b;}
    else if(!strcmp(k,"platter"))platter_move(d,strtof(v,NULL));
    else if(!strcmp(k,"sample_position"))seek_sample(d,strtod(v,NULL));
    else if(!strcmp(k,"wave_scrub")){
        float now=clampf(strtof(v,NULL),0.f,1.f);
        if(fabsf(now-d->wave_cursor)>.00001f){
            sample_t *s=d->slots[d->slot];
            if(s && s->frames>4){
                double age=d->audio_clock-d->last_wave_frame;
                if(age>d->host_rate*.24)d->wave_seek_seen=0;
                if(d->wave_seek_seen){
                    float delta=now-d->wave_cursor;
                    /* Waveform slider is a local vinyl stroke: one complete
                     * travel equals about 1.5 seconds of audio, regardless of
                     * whether the source file is 2 or 45 seconds long. Never
                     * jump the playhead to a file-wide position on each tap. */
                    double dt=fmax(age,d->host_rate*.002);
                    float measured=(float)(delta*(d->host_rate*1.5)/dt);
                    if(fabsf(delta)<.00012f)measured=0.f;
                    float mix=clampf((float)(1.-exp(-dt/(d->host_rate*.021))),.15f,.97f);
                    d->scratch=clampf(d->scratch+(clampf(measured,-4.f,4.f)-d->scratch)*mix,-4.f,4.f);
                }else d->scratch=0.f;
                d->wave_control=1;d->wave_seek_seen=1;
                d->last_wave_frame=d->audio_clock;
            }
            d->wave_cursor=now;
        }
    }
    else if(!strcmp(k,"wave_touch_x")||!strcmp(k,"wave_touch_y")){
        float x=strtof(v,NULL);if(!isfinite(x))return;x=clampf(x,0.f,1.f);
        if(!d->wave_pending)d->wave_at=clock_seconds(d);
        if(!strcmp(k,"wave_touch_x")){d->wave_touch_x=x;d->wave_pending|=1;}
        else{d->wave_touch_y=x;d->wave_pending|=2;}
    }
    else if(!strcmp(k,"touch_x")||!strcmp(k,"touch_y")){
        float now=strtof(v,NULL);if(!isfinite(now))return;now=clampf(now,0.f,1.f);
        if(!d->xy_pending)d->xy_at=clock_seconds(d);
        if(!strcmp(k,"touch_x")){d->touch_x=now;d->xy_pending|=1;}
        else {d->touch_y=now;d->xy_pending|=2;}
    }
    else if(!strcmp(k,"reset")&&(!strcmp(v,"On")||!strcmp(v,"1")))cue_jump(d,0);
}
static int get_param(void*inst,const char*k,char*b,int n){
    deck_t*d=(deck_t*)inst;if(!d||!k||!b||n<2)return 0;
    if(!strcmp(k,"dj5_strip_mode"))return snprintf(b,n,"%s",strip_names[d->strip.mode]);
    if(!strcmp(k,"dj5_strip_status"))return strip_status(d,b,n);
    if(!strcmp(k,"dj5_bend_mode"))return snprintf(b,n,"%s",bend_names[d->bend_mode]);
    if(!strncmp(k,"dj5_",4))return five_get(d,k+4,b,n);
    if(!strcmp(k,"map_status")){
        if(d->map_msg[0])return snprintf(b,n,"%s",d->map_msg);
        return snprintf(b,n,"Bank %c  /  %s",'A'+d->map_view,map_enabled(d,d->map_view)?"tap to edit":"touch only");
    }
    if(!strncmp(k,"map_label",9)){
        int i=atoi(k+9),j=d->map_view;if(i<0||i>=16)return 0;
        if(!map_enabled(d,j))return snprintf(b,n,"%c%02d    --",'A'+j,i+1);
        return snprintf(b,n,"%c%02d    %d",'A'+j,i+1,map_bank(d,j)[i]);
    }
    if(!strcmp(k,"link_state"))return snprintf(b,n,"%s",d->bypass?"ORIGINAL CUES":"CUE FILES ON");
    if(!strncmp(k,"link_name",9)&&k[9]>='1'&&k[9]<='8'&&!k[10]){
        int i=8+k[9]-'1';sample_t*s=d->slots[i];
        return snprintf(b,n,"%s",s&&s->data?s->name:"Original cue");
    }
    if(vs_browser_get(d->browser,k,b,n))return (int)strlen(b);
    if(!strcmp(k,"deck_play")||!strcmp(k,"deck_stop")||!strcmp(k,"test_tap")||
       !strcmp(k,"set_cue")||!strncmp(k,"hot_cue",7)||!strncmp(k,"browse_quick",12)||
       !strncmp(k,"browse_pick",11)||!strncmp(k,"pattern_tap",11))return snprintf(b,n,"0");
    if(!strcmp(k,"bank_a_learn_start")||!strcmp(k,"bank_a_learn_cancel")||
       !strcmp(k,"bank_a_reset"))return snprintf(b,n,"0");
    if(!strcmp(k,"cut_learn_start")||!strcmp(k,"cut_learn_cancel")||
       !strcmp(k,"cut_learn_reset"))return snprintf(b,n,"0");
    if(!strcmp(k,"midi_cut_revision"))return snprintf(b,n,"%u",d->midi_cut_revision);
    if(!strcmp(k,"cut_learn_status")){
        if(d->cut_learn_active){
            if(d->cut_learn_conflict)return snprintf(b,n,"NOTE %d USED: TRY ANOTHER",d->last_midi_note);
            return snprintf(b,n,"PRESS UNUSED MIDI NOTE");
        }
        return snprintf(b,n,d->cut_note_custom?"CUT LEARNED: NOTE %d":"A13 CUT: NOTE %d",
                        d->cut_note_custom?d->cut_note:d->bank_a_note[12]);
    }
    if(!strcmp(k,"midi_cut_last")){
        if(d->last_midi_note<0)return snprintf(b,n,"NO MIDI NOTES RECEIVED");
        return snprintf(b,n,"CH%d NOTE %d %s V%d",d->last_midi_channel,
                        d->last_midi_note,d->last_midi_down?"ON":"OFF",d->last_midi_velocity);
    }
    if(!strcmp(k,"bank_a_revision"))return snprintf(b,n,"%u",d->bank_a_revision);
    if(!strcmp(k,"active_gesture"))return snprintf(b,n,"%s",d->pattern>=56?battle[d->pattern-56].name:extended_patterns[d->pattern]);
    if(!strncmp(k,"bank_c_",7)||!strncmp(k,"bank_d_",7)||!strncmp(k,"bank_e_",7)||!strncmp(k,"bank_f_",7)){
        int bx=k[5]-'c';char letter='C'+bx;
        if(strcmp(k+7,"status"))return snprintf(b,n,"0");
        if(d->learning)return snprintf(b,n,d->conflict?"RETRY %c%02d NOTE %d":"PRESS %c%02d",'B'+d->learning,d->step+1,d->last_midi_note);
        if(d->conflict==bx+1)return snprintf(b,n,"BUSY NOTE: LEARN %c",letter);
        if(d->enabled[bx])for(int i=0;i<16;i++)if(occupied(d,bx,d->extra[bx][i]))return snprintf(b,n,"OVERLAP: LEARN %c",letter);
        return snprintf(b,n,d->enabled[bx]?"%c ON - SAVE PROJECT":"%c TOUCH ONLY",letter);
    }
    if(!strcmp(k,"bank_b_status")){
        if(d->b_learning)return snprintf(b,n,d->b_conflict?"NOTE IN USE • RETRY B%02d":"PRESS B%02d",d->b_next+1);
        for(int i=0;i<16;i++)if(memchr(d->bank_a_note,d->b_note[i],16)||
           (d->cut_note_custom&&d->b_note[i]==d->cut_note))return snprintf(b,n,"OVERLAP: LEARN B");
        return snprintf(b,n,d->b_custom?"B LEARNED":"B DEFAULT");
    }
    if(!strcmp(k,"bank_a_status")){
        if(d->bank_a_learn_active){
            if(d->bank_a_duplicate)return snprintf(b,n,"DUP NOTE %d / RETRY A%02d",
                d->bank_a_last_note,d->bank_a_learn_next+1);
            return snprintf(b,n,"LEARN: PRESS PAD A%02d",d->bank_a_learn_next+1);
        }
        return snprintf(b,n,d->bank_a_custom?"BANK A: LEARNED (16)":"BANK A: C0 MAJOR");
    }
    if(!strncmp(k,"bank_a_note",11)){
        char*end=NULL;long pad=strtol(k+11,&end,10);
        if(end&&!*end&&pad>=1&&pad<=16){
            int idx=(int)pad-1;
            if(d->bank_a_learn_active){
                if(idx<d->bank_a_learn_next)return snprintf(b,n,"A%02ld = %d",pad,d->bank_a_candidate[idx]);
                return snprintf(b,n,"A%02ld = ---",pad);
            }
            return snprintf(b,n,"A%02ld = %d",pad,d->bank_a_note[idx]);
        }
    }
    if(!strcmp(k,"hold_cue"))return snprintf(b,n,"%s",d->hold_cue?"On":"Off");
    if(!strcmp(k,"cut_pad"))return snprintf(b,n,"%s",(d->cut_pad||d->a13_down)?"On":"Off");
    if(!strncmp(k,"pattern_hold",12)){
        char *end=NULL;long which=strtol(k+12,&end,10);
        if(end && !*end && which>=1 && which<=13)
            return snprintf(b,n,"%s",(d->legacy_pad_gates&(1u<<(which-1)))?"On":"Off");
    }
    if(!strcmp(k,"hot_store"))return snprintf(b,n,"%s",d->hot_store?"On":"Off");
    if(!strcmp(k,"cue_info")){
        char hot[9];for(int i=0;i<8;i++)hot[i]=hot_target(d,i+1)>=8?'*':(d->cue_valid[d->base_slot]&(2u<<i))?'1'+i:'-';hot[8]=0;
        return snprintf(b,n,"CUE:%s HOT:%s",(d->cue_valid[d->slot]&1u)?"SET":"START",hot);
    }
    if(!strcmp(k,"test_count"))return snprintf(b,n,"TAPS: %u  MOTOR: %s",d->test_taps,d->motor?"ON":"OFF");
    /* Developer-only readouts, intentionally not bound to VST/UI parameters. */
    if(!strcmp(k,"debug_head"))return snprintf(b,n,"%.3f",d->head);
    if(!strcmp(k,"debug_grip"))return snprintf(b,n,"%d",d->platter.held);
    if(!strcmp(k,"debug_carry"))return snprintf(b,n,"%d",d->carry_active);
    if(!strcmp(k,"debug_speed"))return snprintf(b,n,"%.5f",d->speed);
    if(!strcmp(k,"debug_phase"))return snprintf(b,n,"%.8f",d->phase);
    if(!strcmp(k,"bank_number"))return snprintf(b,n,"%d",d->bank_number);
    if(!strcmp(k,"bank_save")||!strcmp(k,"bank_load"))return snprintf(b,n,"0");
    if(!strcmp(k,"slot"))return snprintf(b,n,"%d",d->base_slot+1);
    if(!strcmp(k,"pattern"))return snprintf(b,n,"%s",patterns[d->pattern<8?d->pattern:0]);
    if(!strcmp(k,"pattern_ext"))return snprintf(b,n,"%s",extended_patterns[d->pattern<EXT_PATTERNS?d->pattern:0]);
    if(!strcmp(k,"modwheel_mode"))return snprintf(b,n,"%s",d->modwheel_mode?"Crossfader":"Scratch");
    if(!strcmp(k,"curve"))return snprintf(b,n,"%s",curves[d->curve]);
    if(!strcmp(k,"cut_in"))return snprintf(b,n,"%.2f",100.f*d->cut_in);
    if(!strcmp(k,"hamster"))return snprintf(b,n,"%s",onoff[d->hamster]);
    if(!strcmp(k,"motor"))return snprintf(b,n,"%s",onoff[d->motor]);
    if(!strcmp(k,"touch"))return snprintf(b,n,"%s",onoff[d->touch]);
    if(!strcmp(k,"rpm"))return snprintf(b,n,"%s",rpms[d->rpm]);
    if(!strcmp(k,"pitch_range"))return snprintf(b,n,"%d",d->pitch_range?16:8);
    if(!strcmp(k,"pitch_reset"))return snprintf(b,n,"0");
    if(!strcmp(k,"pitch"))return snprintf(b,n,"%.2f",deck_pitch_target(d));
    if(!strcmp(k,"scratch"))return snprintf(b,n,"%.2f",d->scratch);
    if(!strcmp(k,"fader"))return snprintf(b,n,"%.1f",d->crossfade*100);
    if(!strcmp(k,"tempo"))return snprintf(b,n,"%.1f",d->bpm);
    if(!strcmp(k,"reset"))return snprintf(b,n,"0");
    if(!strcmp(k,"platter"))return snprintf(b,n,"%.3f",d->platter.angle);
    if(!strcmp(k,"wave_touch_x"))return snprintf(b,n,"%.5f",d->wave_touch_x);
    if(!strcmp(k,"wave_touch_y"))return snprintf(b,n,"%.5f",d->wave_touch_y);
    if(!strcmp(k,"touch_x"))return snprintf(b,n,"%.4f",d->touch_x);
    if(!strcmp(k,"touch_y"))return snprintf(b,n,"%.4f",d->touch_y);
    if(!strcmp(k,"spin_phase"))return snprintf(b,n,"%.5f",d->visual_phase);
    if(!strcmp(k,"sample_position"))return snprintf(b,n,"%.6f",sample_position(d));
    if(!strncmp(k,"hot_midi",8) && k[8]>='1' && k[8]<='8' && !k[9]){
        int notes[8];hot_midi_notes(d,notes);
        return snprintf(b,n,"MIDI %d",notes[k[8]-'1']);
    }
    if(!strcmp(k,"wave_scrub"))return snprintf(b,n,"%.5f",d->wave_cursor);
    if(!strcmp(k,"waveform_revision"))return snprintf(b,n,"%u",d->wave_revision);
    if(!strncmp(k,"wave_bin_",9)){
        char *end=NULL;long ix=strtol(k+9,&end,10);
        if(end && !*end && ix>=0 && ix<WAVE_BINS){
            sample_t *s=d->slots[d->slot];
            return snprintf(b,n,"%.5f",s?s->wave[ix]:0.f);
        }
    }
    if(!strcmp(k,"status"))return snprintf(b,n,"%s",d->slots[d->slot]&&d->slots[d->slot]->data?"Loaded":"No sample");
    if(!strcmp(k,"loaded_name"))return snprintf(b,n,"%s",d->slots[d->slot]?d->slots[d->slot]->name:"No sample");
    return 0;
}
/* Read-only visual outputs. Called only with the bridge deck lock held.
 * No allocation, scan or mutation of audio state. */
float vs_precision_value(void *deck,int offset){
    deck_t *d=deck;const sample_t *s=d->slots[d->slot];
    if(offset<0||offset>=VS_PRECISION_COUNT||!s||!s->data)return .5f;
    unsigned bin=(unsigned)offset/2;const VSPrecisionPeak *p=bin<VS_PRECISION_DECK?
        &s->deck_peaks[bin]:&s->sample_peaks[bin-VS_PRECISION_DECK];
    return .5f+.5f*((offset&1)?p->high:p->low);
}
void vs_precision_copy(void *deck,float *out){
    deck_t *d=deck;const sample_t *s=d->slots[d->slot];
    if(!s||!s->data){for(int i=0;i<VS_PRECISION_COUNT;i++)out[i]=.5f;return;}
    for(unsigned i=0;i<VS_PRECISION_DECK;i++){
        out[2*i]=.5f+.5f*s->deck_peaks[i].low;out[2*i+1]=.5f+.5f*s->deck_peaks[i].high;
    }
    for(unsigned i=0;i<VS_PRECISION_SAMPLES;i++){
        int j=2*(VS_PRECISION_DECK+i);
        out[j]=.5f+.5f*s->sample_peaks[i].low;out[j+1]=.5f+.5f*s->sample_peaks[i].high;
    }
}
/* Screen-side parameter control, audio-side interpolation. Cut-in lives close
 * to the closed edge, as it does on a performance DJ crossfader. */
static float fader_gain(deck_t*d){
    float x=d->hamster?1.f-d->crossfade:d->crossfade;
    if(d->curve==0)return clampf((x-d->cut_in)/.095f,0.f,1.f);
    return sinf(x*(float)PI*.5f);
}
static void retire_sample(deck_t*d,sample_t*s){
    /* Only the final slot owner may enqueue the intrusive list node. */
    if(s&&atomic_load_explicit(&s->refs,memory_order_relaxed)>1){
        atomic_fetch_sub_explicit(&s->refs,1,memory_order_relaxed);
        return;
    }
    if(s){sample_t*first=atomic_load_explicit(&d->retired,memory_order_relaxed);
        do{s->next=first;}while(!atomic_compare_exchange_weak_explicit(&d->retired,&first,s,memory_order_release,memory_order_relaxed));}
}
static void render_chunk(deck_t*d,float*out,int frames){
    Studio*v=&d->studio;
    for(int slot=0;slot<ALL_SLOTS;slot++){
        sample_t *incoming=atomic_exchange_explicit(&d->pending[slot],NULL,memory_order_acq_rel);
        if(incoming){
            int changed=atomic_exchange_explicit(&d->pending_cue_clear[slot],0,memory_order_acq_rel);
            if(changed&&slot==d->base_slot)keep_marks(d);
            if(slot>=8&&(d->pinned&(1u<<(slot-8)))){
                changed=1;
                d->pinned&=~(1u<<(slot-8));
            }
            if(changed){
                if(slot>=8)v->m.edit[slot-8]=(Edit){.to=1,.depth=1,.color=slot-8};
                v->revision++;
                d->cue_valid[slot]=0;
                d->active_cue[slot]=0;
                memset(d->cue_points[slot],0,sizeof d->cue_points[slot]);
            }
            sample_t *old=d->slots[slot];d->slots[slot]=incoming;
            retire_sample(d,old);
            if(slot>=8){
                d->bank_a_revision++;
                if(slot==d->slot&&!incoming->data){switch_deck(d,d->base_slot);cue_jump(d,slot-7);}
            }else if(slot==d->base_slot&&d->slot>=8)switch_deck(d,slot);
            if(slot==d->slot){d->head=0;align_record(d);d->phase=0;reset_voice(d);clear_grip(d);d->wave_revision++;}
        }
    }
    sample_t*preview=atomic_exchange_explicit(&d->pending_audition,NULL,memory_order_acq_rel);
    if(preview){retire_sample(d,d->audition);d->audition=preview;d->audition_head=0;}
    if(atomic_exchange_explicit(&d->cancel_audition,0,memory_order_acq_rel)){
        retire_sample(d,d->audition);d->audition=NULL;
    }
    apply_pending_xy(d);
    apply_pending_wave_touch(d);
    sample_t*s=d->slots[d->slot];
    const int have_sample=s&&s->data&&s->frames>=4;
    if(!have_sample)trigger_pattern(d,0);
    const double ratio=SR/d->host_rate, turns=nominal_rpm(d);
    int sc=sel(d);Edit e=sc?v->m.edit[sc-1]:(Edit){.to=1,.depth=1};
    double mark=marker(d,d->slot,sc);
    double lo=(e.to<1||e.back||e.attack||e.release||v->listen)?mark:0;
    double hi=have_sample&&e.to*s->frames>=lo+2?e.to*s->frames:have_sample?s->frames:1;
    double pitch=e.st?exp2(e.st/12.):1;
    double level_db=e.db?pow(10,e.db/20.):1;
    double direction=e.back?-1:1;
    const double motor=turns/BASE_RPS*(1.+clampf(deck_pitch_target(d),-(d->pitch_range?16.f:8.f),d->pitch_range?16.f:8.f)/100.);
    const double a_gain=1.-exp(-1./(.00035*d->host_rate));
    /* The extra coefficient is only evaluated for a released flick.
     * Both audio and display still follow the same signed PCM position. */
    double carry_mix=0.;
    strip_tick(d);
    const float cut=fader_gain(d),mute_step=(float)(1./(.0015*d->host_rate));
    /* A short independent de-click ramp keeps the crossfader responsive
     * even in the middle of a 256-frame free-running motor quantum. */
    if(cut!=d->gain_target){
        d->gain_target=cut;
        d->gain_left=VS_LIVE_FRAMES;
        d->gain_delta=(cut-d->live_gain)/VS_LIVE_FRAMES;
    }
    const double bps=d->bpm/60.*(v->m.rate==1?1:v->m.rate==2?2:.5),phase_step=bps/d->host_rate;
    const double transport_step=d->bpm/60./d->host_rate;
    const double step_len=.25*(1<<v->m.span);
    const double last=have_sample?s->frames-1.:0.;
    double visual_origin=d->head,wrap_frames=0.,hand_frames=0.;
    const double idle_flick=vs_platter_idle_flick(&d->platter);
    const double idle_time=d->motor?VS_PLATTER_LIFT_RUNNING:
        (idle_flick?VS_CARRY_INFERRED_WINDOW:VS_PLATTER_LIFT_STOPPED);
    const double grip_timeout=(d->platter.last+idle_time)*d->host_rate;
    for(int i=0;i<frames;i++){
        if(v->queued&&(v->ppq>=v->quant_due||v->quant_due-v->ppq>1.4)){
            int todo=v->queued;v->queued=0;v->internal=1;trigger_pattern(d,todo);v->internal=0;
        }
        v->ppq+=transport_step;
        double fraction=0;int move=0;
        if(v->sequence){
            int cell=(int)(v->sequence_at/step_len);
            if(cell<16&&(cell&1)&&v->sequence_at/step_len-cell<v->m.swing/200.)cell--;
            if(cell>=16){
                v->sequence=v->playing=0;trigger_pattern(d,0);tell(v,"Routine done");
            }else{
                if(v->beat!=cell){
                    v->beat=cell;int t=v->m.beats[cell];v->playing=0;
                    v->internal=1;trigger_pattern(d,t<88?t:0);v->internal=0;
                    if(t>=88&&t<=91){v->playing=1;v->playing_slot=t-88;v->custom_at=0;}
                }
                double swing=v->m.swing/200.;
                fraction=(v->sequence_at/step_len-cell-((cell&1)?swing:0))/(1+((cell&1)?-swing:swing));
                move=v->m.beats[cell];v->sequence_at+=phase_step;
            }
        }
        const int pattern=d->hold_cue?0:d->pattern;
        int pressed=d->platter.held||d->touch||d->scratch_control||d->wave_control||pattern||v->playing||v->sequence;
        if(v->m.slip&&d->motor&&have_sample){
            if(pressed&&!v->slipping){v->slipping=1;v->ghost=d->head;}
            if(v->slipping&&!pressed){
                d->head=v->ghost;v->slipping=0;clear_grip(d);d->speed=d->voice.motor=motor;d->quantum=0;
                d->cue_fade=0;align_record(d);visual_origin=d->head;
            }else if(v->slipping){
                v->ghost+=ratio*motor*pitch*direction;
                if(v->ghost>=hi||v->ghost<lo)v->ghost=lo+(v->ghost-lo)-floor((v->ghost-lo)/(hi-lo))*(hi-lo);
            }
        }else v->slipping=0;
        if(e.reset&&!v->m.slip&&!pressed&&v->freeze_return){d->head=e.back?hi-1:mark;clear_grip(d);reset_voice(d);d->cue_fade=0;}
        v->freeze_return=pressed;
        if(pattern!=d->last_pattern){
            if(pattern){
                vs_platter_end(&d->platter);
                d->raw_held=d->dj_held=d->replay_grab=d->wave_held=d->wave_pending=0;d->wave_touch_y=0.f;
                d->platter.release=0;
                d->pad_gain=0.f;
            }else{
                if(d->motor&&!d->hold_cue){
                    d->voice_gain=.90*d->pad_gain;
                    d->slip_left=(unsigned)(VS_PLATTER_SLIP_DURATION*d->host_rate);
                    d->quantum=0;
                }else{
                    /* A pad released with motor off must not leave a scratch tail. */
                    reset_voice(d);
                }
            }
            d->last_pattern=pattern;
        }
        if(d->platter.held&&!d->raw_held&&!d->dj_held&&!d->replay_grab&&!d->touch&&d->audio_clock>(d->wave_held?(d->platter.last+2.)*d->host_rate:grip_timeout)){
            vs_platter_end(&d->platter);d->wave_held=0;d->wave_touch_y=0.f;
            /* Infer a lift only from a sustained, fast XY stroke.
             * Taking the last moving value avoids friction before lift. */
            d->platter.xy_release_rps=idle_flick;
            d->platter.last_motion=clock_seconds(d);
        }
        if(d->carry_active&&(d->platter.held||pattern||d->hold_cue||d->touch||
                             d->wave_control||d->scratch_control||!have_sample)){
            d->carry_active=d->carry_prime=0;
            d->quantum=0; /* a re-grab takes ownership on this sample */
        }
        if(d->platter.release&&!pattern&&!d->hold_cue&&!d->touch && have_sample){
            const double flick=d->platter.xy?d->platter.xy_release_rps:
                vs_platter_flick(&d->platter,clock_seconds(d));
            const double seed=flick/BASE_RPS;
            /* A weak lift should not slow an already-running deck to a crawl.
             * A deliberate flick can still take over above normal hand speed. */
            if(flick!=0. && (!d->motor||!d->platter.xy||fabs(seed)>=motor*.65)){
                d->platter.release=0;
                d->carry_seed=seed;
                d->carry_touch=d->platter.xy;
                d->carry_active=d->carry_prime=1;
                d->slip_left=0;
                d->quantum=0;
            }else if(d->platter.xy){
                /* A normal finger lift is not transport PLAY. Park with the
                 * motor off, or resume at its settled pitch with PLAY on.
                 * Keep the existing gain interpolation to de-click. */
                d->speed=d->voice.motor=d->motor?motor:0.;
                d->slip_left=0;
                d->platter.release=0;
                d->quantum=0;
            }else if(d->motor){
                /* Keep the legacy non-touch/MIDI handoff. */
                d->platter.release=0;
                d->slip_left=(unsigned)(VS_PLATTER_SLIP_DURATION*d->host_rate);
                d->quantum=0;
            }
        }
        if(d->slip_left&&(d->platter.held||!d->motor||pattern||d->hold_cue||d->touch||
                          d->wave_control||d->scratch_control)){
            d->slip_left=0;
            d->quantum=0;
        }
        double x=d->head,volume=0;
        double step_rate=1;
        if(v->sequence){
            /* Length sets the time for the motion. Gate controls the audible
               part of that time, independently of the motion rate. */
            double len=v->m.len[v->beat];
            fraction=fmin(1.,fmax(0.,fraction/len));
            step_rate=v->m.speed[v->beat]*fmax(.01,1.+v->m.accel[v->beat]*(2*fraction-1))/len;
        }
        if(v->listen&&have_sample){
            volume=.9;d->head+=ratio*direction*pitch;
            if(d->head>=hi||d->head<lo){v->listen=0;d->head=e.back?hi-1:mark;}
        }else if(v->playing){
            int j=v->playing_slot-1;Mix*m=&v->m;
            int count=j<0?m->count:m->extra[j].count;
            double beats=j<0?m->length:m->extra[j].length;
            Stroke*points=j<0?m->trace:m->extra[j].trace;
            if(count<2||beats<=0||v->custom_at>=beats){v->playing=0;}
            else{
                double p=v->custom_at/beats*(count-1);int a=(int)p;if(a>=count-1)a=count-2;
                double t=p-a,delta=points[a].pos*(1.-t)+points[a+1].pos*t;
                x=(e.back?hi-1:mark)+direction*delta*e.depth*pitch;
                volume=points[a].gain*(1.-t)+points[a+1].gain*t;
                v->custom_at+=phase_step*step_rate;d->head=fmin(last,fmax(0.,x));
            }
        }else if(v->sequence&&move>=92){
            double speed=v->m.speed[v->beat],scale=fraction+v->m.accel[v->beat]*(fraction*fraction-fraction);
            x=(e.back?hi-1:mark)+direction*(move==92?scale:1-scale)*SR*step_len/bps*speed*e.depth*pitch;
            d->head=fmin(last,fmax(0.,x));volume=.9;
        }else if(v->sequence&&!pattern){volume=0;}
        else if(pattern){
            /* Sample-accurate pad trajectories and cuts, rendered by the same cubic voice. */
            double slope;float gate;
            double duration=pattern>=56?battle[pattern-56].beats:pattern>=24?routines[pattern-24].beats:(pattern>=21?2.:1.);
            double at=(pattern>=56?battle_motion(pattern-56,d->phase,&slope,&gate):pattern>=24?dj_routine(pattern-24,d->phase,&slope,&gate):
                       sc_gesture(pattern,d->phase,&slope,&gate))*SR;
            unsigned selected=d->active_cue[d->slot];
            if(selected>8)selected=0;
            double cue=(d->cue_valid[d->slot]&(1u<<selected))?d->cue_points[d->slot][selected]:0.;
            x=(e.back?hi-1:cue)+at*e.depth*direction*pitch;
            d->head=fmin(last,fmax(0.,x));
            d->speed=slope*bps/duration;
            double speed=fabs(d->speed);
            double level=speed>=1.?1.:log1p(4*speed)*.6213349;
            d->preset_cut=gate<.5f;
            d->pad_gain+=(float)(a_gain*(gate*level-d->pad_gain));
            if(d->pad_gain<1.e-7f)d->pad_gain=0.f;
            volume=.90*d->pad_gain;
            double groove=1;
            if(v->m.swing>0){
                double sub=d->phase*duration*2;groove=1.+(((int)sub&1)?-1.:1.)*v->m.swing/200.;
            }
            d->phase+=phase_step*step_rate/(duration*groove);
            if(d->phase>=1.)trigger_pattern(d,0);
        }else{
            if(!d->quantum){
                double error=0.;
                int held=0, touch_velocity=0;
                if(!d->hold_cue&&(d->platter.held||d->platter.release)){
                    touch_velocity=d->platter.xy&&d->platter.held;
                    if(!d->platter.xy){
                        double target=d->platter.anchor+d->platter.turns*SR/BASE_RPS;
                        if(have_sample)target=fmin(last,fmax(0.,target));
                        error=(target-d->head)/SR;
                    }
                    held=1;
                    d->platter.release=0;
                }else if(!d->hold_cue){
                    if(d->wave_control && d->audio_clock-d->last_wave_frame>=d->host_rate*.36)
                        d->wave_control=d->wave_seek_seen=0;
                    if(d->scratch_control && d->audio_clock-d->last_scratch_frame>=d->host_rate*.22)
                        d->scratch_control=0;
                    if(d->wave_control){
                        double age=(d->audio_clock-d->last_wave_frame)/d->host_rate;
                        error=d->scratch*(1.-clampf((float)((age-.065)/.105),0.f,1.f))/40.;
                        held=1;
                    }else if(d->scratch_control||d->touch){
                        error=d->scratch/40.;
                        held=1;
                    }
                }
                sc_plan(&d->voice,d->speed,d->voice_gain,error,
                        d->hold_cue?1.:motor,d->motor||d->hold_cue,held,1.f,d->host_rate);
                /* Short ramp for live fingers only. Preserve controller,
                 * automation and free-running motor timing. */
                const unsigned run=touch_velocity&&!d->replay_grab&&!d->dj_held?VS_LIVE_FRAMES:SC_QUANTUM;
                if(touch_velocity){
                    const double next=(d->replay_grab?d->replay_rate:vs_hand_rate(&d->hand,clock_seconds(d)))/BASE_RPS;
                    d->voice.rate_to=next;
                    d->voice.rate_step=(next-d->speed)/run;
                    d->voice.gain_to=fmin(1.,fabs(next)*.875*d->voice.fader);
                    d->voice.gain_step=(d->voice.gain_to-d->voice_gain)/run;
                }else if(d->carry_active){
                    const double goal=d->motor?motor:0.;
                    double next;
                    if(d->carry_prime){
                        /* Keep rate continuous at lift. Bring the measured
                         * hand velocity in over the existing short quantum. */
                        next=d->carry_seed;
                        d->carry_prime=0;
                    }else if(d->carry_touch&&d->motor&&d->carry_seed<0.&&d->speed>=-.18*goal){
                        /* Backspins can decay naturally, but don't dwell near
                         * silence or audibly wind the motor up from zero. */
                        d->speed=next=goal;
                        d->carry_active=0;
                    }else if(fabs(d->speed-goal)<=VS_CARRY_STOP_RATE){
                        next=goal;
                        d->carry_active=0;
                    }else{
                        if(carry_mix==0.){
                            const double tau=(d->motor?VS_CARRY_TAU_RUNNING:VS_CARRY_TAU_STOPPED)*(.09+1.4*v->m.momentum);
                            carry_mix=-expm1(-(double)SC_QUANTUM/(d->host_rate*tau));
                        }
                        next=d->speed+(goal-d->speed)*carry_mix;
                    }
                    d->voice.rate_to=next;
                    d->voice.rate_step=(next-d->speed)/SC_QUANTUM;
                    d->voice.gain_to=fmin(1.,fabs(next)*.875*d->voice.fader);
                    d->voice.gain_step=(d->voice.gain_to-d->voice_gain)/SC_QUANTUM;
                }else if(d->slip_left){
                    /* A moving slipmat rapidly takes up the record at lift.
                     * Ramp both rate and gain from their current values,
                     * including across reverse-to-forward releases. */
                    const double grip=-expm1(-(double)SC_QUANTUM/(d->host_rate*VS_PLATTER_SLIP_TAU));
                    d->voice.rate_to=d->speed+grip*(motor-d->speed);
                    d->voice.rate_step=(d->voice.rate_to-d->speed)/SC_QUANTUM;
                    d->voice.gain_to=fmin(1.,fabs(d->voice.rate_to)*.875*d->voice.fader);
                    d->voice.gain_step=(d->voice.gain_to-d->voice_gain)/SC_QUANTUM;
                }
                d->quantum=run;
            }
            if(d->slip_left)--d->slip_left;
            volume=d->voice_gain;
            double sound_rate=d->speed;
            if(!pressed&&v->fx>=4&&v->fx<=7&&v->fx!=6){
                double t=v->fx_age/(.08+v->amount*1.65);
                if(v->fx==4)sound_rate*=fmax(0,1-t);
                if(v->fx==5)sound_rate=-4*fmax(0,1-t);
                if(v->fx==7)sound_rate*=exp(-5*t);
                if(t>=1){d->motor=0;v->fx=0;v->revision++;reset_voice(d);d->quantum=1;volume=0;}
            }
            double advanced=x+ratio*sound_rate*pitch*direction;
            if(have_sample){
                if(d->platter.held){
                    d->head=fmin(hi-1,fmax(lo,advanced));
                    if(d->platter.xy&&!d->hold_cue){
                        /* Draw the same signed rotation used by the voice.
                         * At a clip edge the record can turn past the audio
                         * without storing up any motion for later. */
                        hand_frames+=ratio*d->speed*direction*pitch;
                        visual_origin=d->head;
                        if((x<=0.&&d->speed<0.)||(x>=last&&d->speed>0.))volume=0.;
                    }
                }else{
                    if(advanced<lo||advanced>=hi){
                        const double wrapped=floor((advanced-lo)/(hi-lo))*(hi-lo);
                        advanced-=wrapped;
                        wrap_frames+=wrapped;
                    }
                    d->head=fmax(0.,advanced);
                }
            }
            d->speed+=d->voice.rate_step;d->voice_gain+=d->voice.gain_step;
            if(--d->quantum==0){d->speed=d->voice.rate_to;d->voice_gain=d->voice.gain_to;}
        }
        if(d->cue_fade<1.f)d->cue_fade=fminf(1.f,d->cue_fade+.03f);
        /* Bank A CUT is a finite, 1.5ms ramp, independent of the SC
         * transport and of the physical fader position. MIDI stays sample-timed. */
        d->mute_gain=(d->cut_pad||d->a13_down)?fmaxf(0.f,d->mute_gain-mute_step):fminf(1.f,d->mute_gain+mute_step);
        if(d->strip.left){
            /* The reported fader and the input to the original curve share
               the same position. Keep any pre-existing de-click in flight. */
            strip_advance(d);
            d->gain_target=fader_gain(d);
            if(d->gain_left)d->gain_delta=(d->gain_target-d->live_gain)/d->gain_left;
            else d->live_gain=d->gain_target;
        }
        if(d->gain_left){
            d->live_gain+=d->gain_delta;
            if(!--d->gain_left)d->live_gain=d->gain_target;
        }
        if(v->sequence&&fraction>=v->m.gate[v->beat])volume=0;
        if(x<lo||x>=hi)volume=0;
        if(e.attack>0)volume*=clampf((e.back?hi-x:x-lo)/(e.attack*.001*SR),0,1);
        if(e.release>0)volume*=clampf((e.back?x-lo:hi-x)/(e.release*.001*SR),0,1);
        volume*=d->cue_fade*d->mute_gain*d->live_gain;
        double stroke_gain=volume;
        volume*=level_db;
        if(have_sample && volume>1.e-7 && x>=0. && x<s->frames){
            for(int ch=0;ch<2;ch++){
                double value=volume*sc_read_stride(s->data+ch,s->frames,x,2);
                if(!pattern)value+=sc_dither(&d->voice);
                out[2*i+ch]=(float)fmin(1.,fmax(-1.,value));
            }
        }else out[2*i]=out[2*i+1]=0.f;
        float dl=out[2*i],dr=out[2*i+1];
        fx_tick(v,out+2*i,(int)d->host_rate,d->bpm);
        push_clip(v,(int)d->host_rate,out+2*i,out+2*i+1,x,stroke_gain,have_sample&&(pressed||d->motor||v->listen),dl,dr);
        d->audio_clock+=1.;
    }
    /* After lift preserve the hand-driven angle and follow signed PCM
     * displacement with no snap to a new angle at lift or file wrap. */
    if(have_sample)d->visual_phase=vs_turn_wrap(d->visual_phase+
                    (d->head-visual_origin+wrap_frames+hand_frames)*(BASE_RPS/SR));
    if(d->audition){
        uint32_t end=d->audition->frames;
        if(end>SR*4)end=SR*4;
        for(int i=0;i<frames;i++){
            uint32_t at=(uint32_t)d->audition_head;
            float v=at<end?.72f*fminf(1.f,fminf(at/128.f,(float)(end-at)/128.f)):0.f;
            for(int ch=0;ch<2;ch++)out[2*i+ch]=at<end?
                sc_read_stride(d->audition->data+ch,end,d->audition_head,2)*v:0.f;
            if(at<end)d->audition_head+=SR/d->host_rate;
        }
        if(d->audition_head>=end){retire_sample(d,d->audition);d->audition=NULL;}
    }
}
void vs_set_output_rate(void *inst,double rate){
    deck_t*d=(deck_t*)inst;
    if(d && rate>=8000. && rate<=192000. && d->host_rate!=rate){
        strip_abort(d);d->host_rate=rate;d->audio_clock=0.;
        reset_voice(d);clear_grip(d);
    }
}
void vs_render_float(void*inst,float*out,int frames){
    deck_t*d=(deck_t*)inst;
    if(!d||!out||frames<=0)return;
    while(frames){int n=frames>128?128:frames;render_chunk(d,out,n);out+=n*2;frames-=n;}
}
static void render(void*inst,int16_t*out,int frames){
    float buffer[256];
    while(frames>0){
        int n=frames>128?128:frames;
        vs_render_float(inst,buffer,n);
        for(int i=0;i<n*2;i++)out[i]=(int16_t)lrintf(clampf(buffer[i],-1.f,1.f)*32767.f);
        out+=n*2;frames-=n;
    }
}
static const mpc_engine_t ENGINE={create,destroy,midi,set_param,get_param,render,NULL,NULL};
const mpc_engine_t*mpc_engine(void){return &ENGINE;}

void vs_snapshot_sources(void *inst, vs_project_snapshot *snap){
    deck_t*d=(deck_t*)inst;if(!d||!snap)return;
    pthread_mutex_lock(&d->source_mu);
    memcpy(snap->extra,d->extra,32);memcpy(snap->enabled,d->enabled,2);
    memcpy(snap->ef,d->extra+2,32);memcpy(snap->ef_enabled,d->enabled+2,2);
    memcpy(snap->bank_b_note,d->b_note,16);snap->bank_b_custom=d->b_custom;
    snap->bank=(uint32_t)d->active_bank;
    memcpy(snap->paths,d->sources,sizeof snap->paths);
    memcpy(snap->cue_paths,d->sources+8,sizeof snap->cue_paths);
    snap->bypass=d->bypass;snap->mix=d->studio.m;
    for(int i=0;i<8;i++){
        int j=8+i;
        if(d->pinned&(1u<<i))memcpy(snap->cue_paths[i],d->slots[j]->path,VS_SOURCE_PATH_MAX);
        unsigned bits=atomic_load(&d->pending_cue_clear[j])?0:d->cue_valid[j];
        snap->linked_bits[i]=(bits&1u)|((bits>>i)&2u);
        snap->linked_marks[i][0]=d->cue_points[j][0];
        snap->linked_marks[i][1]=d->cue_points[j][i+1];
    }
    memcpy(snap->bank_a_note,d->bank_a_note,sizeof d->bank_a_note);
    snap->bank_a_custom=d->bank_a_custom?1u:0u;
    strip_store(d,snap);
    snap->reserved_midi[0]=(uint8_t)(d->cut_note_custom?1:0);
    snap->reserved_midi[1]=(uint8_t)(d->cut_note_custom?d->cut_note:0);
    for(int slot=0;slot<MAX_SLOTS;slot++){
        snap->cue_bits[slot]=d->cue_valid[slot];
        memcpy(snap->cue_frames[slot],d->cue_points[slot],sizeof snap->cue_frames[slot]);
        memcpy(snap->extra_cue_frames[slot],d->cue_points[slot]+5,sizeof snap->extra_cue_frames[slot]);
    }
    pthread_mutex_unlock(&d->source_mu);
}
void vs_restore_sources(void *inst, const vs_project_snapshot *snap){
    deck_t*d=(deck_t*)inst;if(!d||!snap)return;
    pthread_mutex_lock(&d->source_mu);
    map_cancel(d);
    stop_custom(&d->studio);
    d->studio.m=snap->version>=11u?snap->mix:defaults();d->studio.followed=0;d->studio.revision++;
    d->active_bank=(int)snap->bank;
    if(d->active_bank)d->bank_number=d->active_bank;
    memcpy(d->sources,snap->paths,sizeof snap->paths);
    switch_deck(d,d->base_slot);
    d->pinned=0;
    d->bypass=snap->version>=10u&&snap->bypass;
    memset(d->sources+8,0,sizeof snap->cue_paths);
    if(snap->version>=10u)memcpy(d->sources+8,snap->cue_paths,sizeof snap->cue_paths);
    for(int i=0;i<8;i++){
        int j=8+i;unsigned bits=snap->version>=10u?snap->linked_bits[i]:0;
        d->cue_valid[j]=(bits&1u)|((bits&2u)<<i);
        d->active_cue[j]=0;
        memset(d->cue_points[j],0,sizeof d->cue_points[j]);
        if(bits&1u)d->cue_points[j][0]=snap->linked_marks[i][0];
        if(bits&2u)d->cue_points[j][i+1]=snap->linked_marks[i][1];
        atomic_store(&d->pending_cue_clear[j],0);
    }
    /* Saved custom maps win. Legacy/unlearned projects use the built-in
     * Key 37 G2 Notes map just like a new instance. */
    if(snap->version>=4u && snap->bank_a_custom){
        memcpy(d->bank_a_note,snap->bank_a_note,16);
        d->bank_a_custom=1;
                        if(d->cut_note_custom&&memchr(d->bank_a_note,d->cut_note,16)){
                            d->cut_note_custom=0;d->cut_pad=0;
                        }
    }else{
        memcpy(d->bank_a_note,kDefaultBankANotes,sizeof d->bank_a_note);
        d->bank_a_custom=0;
    }
    d->cut_note_custom=(snap->version>=5u && snap->reserved_midi[0]==1);
    d->cut_note=d->cut_note_custom?snap->reserved_midi[1]:0;
    d->learning=d->conflict=0;memset(d->enabled,0,4);
    if(snap->version>=9u){memcpy(d->extra+2,snap->ef,32);memcpy(d->enabled+2,snap->ef_enabled,2);}
    if(snap->version>=8u){memcpy(d->extra,snap->extra,32);memcpy(d->enabled,snap->enabled,2);}
    d->b_custom=snap->version>=7u&&snap->bank_b_custom;
    memcpy(d->b_note,d->b_custom?snap->bank_b_note:default_b,16);
    d->a13_down=d->b_learning=0;
    if(d->cut_note_custom&&memchr(d->bank_a_note,d->cut_note,16))d->cut_note_custom=0;
    d->cut_learn_active=0;
    d->cut_learn_conflict=0;
    d->bank_a_learn_active=0;
    d->bank_a_learn_next=0;
    d->cut_pad=0; /* never restore a held CUT from a saved project */
    /* Revalidate only after all user maps and their aliases are restored. */
    strip_load(d,snap);strip_recheck(d);
    d->bank_a_revision++;
    for(int slot=0;slot<MAX_SLOTS;slot++){
        d->cue_valid[slot]=snap->cue_bits[slot]&(snap->version>=6u?511u:31u);
        d->active_cue[slot]=0;
        memcpy(d->cue_points[slot],snap->cue_frames[slot],sizeof snap->cue_frames[slot]);
        memset(d->cue_points[slot]+5,0,sizeof snap->extra_cue_frames[slot]);
        if(snap->version>=6u)memcpy(d->cue_points[slot]+5,snap->extra_cue_frames[slot],sizeof snap->extra_cue_frames[slot]);
        atomic_store_explicit(&d->pending_cue_clear[slot],0,memory_order_release);
    }
    pthread_mutex_unlock(&d->source_mu);
    /* The browser worker reloads each slot (and tries the packed bank if the
     * original path no longer exists). Project load remains nonblocking. */
    for(int i=0;i<MAX_SLOTS;i++)
        vs_browser_restore_slot(d->browser,i,snap->paths[i],d->active_bank);
    for(int i=0;i<8;i++)
        vs_browser_restore_slot(d->browser,8+i,snap->version>=10u?snap->cue_paths[i]:NULL,0);
}

int five_unchanged(const Mix*m){Mix df=defaults();return !memcmp(m,&df,sizeof df);}
int five_transport(void*p,int known,int running,double tempo,int musical,double ppq){
    deck_t*d=p;Studio*v=&d->studio;
    if(v->m.sync)five_tempo(p,tempo);
    if(!known)return -1;
    if(musical&&running&&isfinite(ppq)&&fabs(ppq)<1e10)v->ppq=ppq;
    int changed=v->seen&&(v->transport!=running);
    if(changed&&!running){d->bend_delta=0;strip_abort(d);}
    if(changed||!v->seen)v->revision++;
    v->seen=1;v->transport=running;
    if(!v->m.follow){v->followed=0;return -1;}
    int act=changed||(running&&!v->followed);v->followed=1;
    if(!act)return -1;
    set_param(p,running?"deck_play":"deck_stop","On");
    return running;
}

