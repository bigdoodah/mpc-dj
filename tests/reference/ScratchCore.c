#include "ScratchCore.h"
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "SC1000Voice.h"

typedef enum { TOUCH_BEGIN, TOUCH_MOVE, TOUCH_END, MOTOR, CUE, PAD, PAD_OFF, STOP } Kind;
typedef struct { Kind kind; int value; float position; } Event;
typedef struct { double t, x, m; } Knot;
typedef struct { Knot notes[4]; unsigned count; double cuts[4][2]; } Gesture;
#define N_EVENTS 128u
static const Gesture gestures[] = {
    {{{0,0,.83},{.28,.203,0},{.78,-.169,0},{1,0,.83}},0,{{0,0}}},
    {{{0,0,.87},{.33,.204,0},{.80,-.153,0},{1,0,.87}},1,{{.295,.365}}},
    {{{0,0,1.1},{.25,.214,0},{.77,-.166,0},{1,0,1.1}},4,
     {{.101,.149},{.441,.489},{.635,.677},{.875,.917}}}
};

struct SLCore {
    float *left, *right;
    uint32_t frames;
    double src, hz, ratio;
    double cursor, cue, anchor, velocity, phase, auto_phase, rotation;
    float gain;
    double sc_gain, hand;
    SCVoice sc;
    unsigned qleft, release_hold;
    unsigned motor_on, touching, one_shot, last_auto;
    int pad;
    _Atomic uint32_t bpm, fader, rpm, auto_cut, pos_ui, rot_ui;
    _Atomic unsigned read_i, write_i, emergency_stop;
    Event events[N_EVENTS];
};

static float clampf(float x,float a,float b){return fminf(b,fmaxf(a,x));}
static double clampd(double x,double a,double b){return fmin(b,fmax(a,x));}
static void setf(_Atomic uint32_t *dst,float f){uint32_t x;memcpy(&x,&f,4);atomic_store_explicit(dst,x,memory_order_relaxed);}
static float getf(const _Atomic uint32_t *src){uint32_t x=atomic_load_explicit(src,memory_order_relaxed);float f;memcpy(&f,&x,4);return f;}
static void enqueue(SLCore *c, Event e){
    unsigned w=atomic_load_explicit(&c->write_i,memory_order_relaxed);
    unsigned r=atomic_load_explicit(&c->read_i,memory_order_acquire);
    if (w-r>=N_EVENTS) { atomic_store_explicit(&c->emergency_stop,1,memory_order_release); return; }
    c->events[w&(N_EVENTS-1)]=e;
    atomic_store_explicit(&c->write_i,w+1,memory_order_release);
}
SLCore *sl_create(const float *left,const float *right,uint32_t n,double src,double hz){
    if(!left||n<4||n>9000000||!isfinite(src)||src<8000||src>384000||!isfinite(hz)||hz<8000||hz>384000)return NULL;
    SLCore *c=calloc(1,sizeof *c);if(!c)return NULL;
    c->left=malloc((size_t)n*sizeof(float));c->right=malloc((size_t)n*sizeof(float));
    if(!c->left||!c->right){sl_destroy(c);return NULL;}
    if(!right)right=left;
    for(uint32_t i=0;i<n;i++){
        c->left[i]=isfinite(left[i])?clampf(left[i],-1.f,1.f):0.f;
        c->right[i]=isfinite(right[i])?clampf(right[i],-1.f,1.f):0.f;
    }
    c->frames=n;c->src=src;c->hz=hz;c->ratio=src/hz;c->pad=-1;c->sc.rng=0xbeefface;
    atomic_init(&c->bpm,0);atomic_init(&c->fader,0);
    atomic_init(&c->rpm,33);atomic_init(&c->auto_cut,0);atomic_init(&c->pos_ui,0);atomic_init(&c->rot_ui,0);
    atomic_init(&c->read_i,0);atomic_init(&c->write_i,0);atomic_init(&c->emergency_stop,0);
    setf(&c->bpm,100.f);setf(&c->fader,1.f);
    return c;
}
void sl_destroy(SLCore *c){if(c){free(c->left);free(c->right);free(c);}}
void sl_set_bpm(SLCore *c,float x){if(isfinite(x))setf(&c->bpm,clampf(x,60,180));}
void sl_set_fader(SLCore *c,float x){if(isfinite(x))setf(&c->fader,clampf(x,0,1));}
void sl_set_cut_pattern(SLCore *c,int p){atomic_store_explicit(&c->auto_cut,p==1||p==2?p:0,memory_order_relaxed);}
void sl_set_rpm(SLCore *c,int rpm){atomic_store_explicit(&c->rpm,rpm==45?45:33,memory_order_relaxed);}
void sl_touch_begin(SLCore *c){enqueue(c,(Event){TOUCH_BEGIN,0,0});}
void sl_touch_travel(SLCore *c,float x){if(isfinite(x))enqueue(c,(Event){TOUCH_MOVE,0,clampf(x,-36,36)});}
void sl_touch_end(SLCore *c){enqueue(c,(Event){TOUCH_END,0,0});}
void sl_motor(SLCore *c,int on){enqueue(c,(Event){MOTOR,on!=0,0});}
void sl_stop(SLCore *c){enqueue(c,(Event){STOP,0,0});}
void sl_cue(SLCore *c,float x){if(isfinite(x))enqueue(c,(Event){CUE,0,clampf(x,0,1)});}
void sl_pad(SLCore *c,int pad,int one_shot){if(pad>=0&&pad<3)enqueue(c,(Event){PAD,pad,one_shot!=0});}
void sl_pad_off(SLCore *c,int pad){enqueue(c,(Event){PAD_OFF,pad,0});}
float sl_position(const SLCore *c){return getf(&c->pos_ui);}
float sl_rotation(const SLCore *c){return getf(&c->rot_ui);}
static double wrap(double x,double extent){return x-floor(x/extent)*extent;}
static void commands(SLCore *c){
    unsigned r=atomic_load_explicit(&c->read_i,memory_order_relaxed);
    const unsigned w=atomic_load_explicit(&c->write_i,memory_order_acquire);
    if(atomic_exchange_explicit(&c->emergency_stop,0,memory_order_acq_rel)){
        r=w;c->pad=-1;c->touching=0;c->motor_on=0;c->velocity=0;
        c->sc.motor=c->sc_gain=0;c->release_hold=0;
    }
    unsigned moves=0;
    while(r!=w){
        Event e=c->events[r&(N_EVENTS-1)];
        /* Keep distinct moves and the final release on separate SC quanta.
           At normal iPhone input rates this does not build a backlog. */
        if(moves && (e.kind==TOUCH_MOVE || e.kind==TOUCH_END))break;
        r++;
        switch(e.kind){
            case TOUCH_BEGIN:
                c->pad=-1;c->touching=1;c->anchor=c->cursor;c->hand=0;c->release_hold=0;
                break;
            case TOUCH_MOVE: if(c->touching)c->hand=e.position;moves++;break;
            case TOUCH_END: c->release_hold=c->touching;c->touching=0;break;
            case MOTOR: c->pad=-1;c->motor_on=e.value;break;
            case STOP: c->pad=-1;c->touching=0;c->motor_on=0;c->velocity=0;c->sc.motor=c->sc_gain=0;c->release_hold=0;break;
            case CUE:
                c->pad=-1;c->touching=0;c->cue=c->cursor=e.position*(c->frames-1);
                c->sc_gain=c->gain=0;c->velocity=0;c->release_hold=0;break;
            case PAD:
                c->pad=e.value;c->one_shot=e.position!=0;c->phase=0;c->touching=0;
                c->motor_on=0;c->cursor=c->cue;c->sc.motor=c->sc_gain=c->gain=0;c->release_hold=0;break;
            case PAD_OFF:
                if(c->pad==e.value){c->pad=-1;c->velocity=0;}
                break;
        }
    }
    atomic_store_explicit(&c->read_i,r,memory_order_release);
}
static float cubic(const float *a,uint32_t frames,double index,int loop){
    const double x=loop?wrap(index,frames):index;
    if(x<0||x>=frames)return 0.f;
    const int i=(int)x,n=(int)frames;
    const float p=a[i], q=a[i+1<n?i+1:(loop?0:n-1)];
    const float m=a[i>0?i-1:(loop?n-1:0)], r=a[i+2<n?i+2:(loop?(i+2)%n:n-1)];
    const float t=(float)(x-i);
    return clampf(p + .5f*t*((q-m)+t*((2*m-5*p+4*q-r)+t*(3*(p-q)+r-m))),-1.f,1.f);
}
static double gesture(const Gesture *g,double phase,double *slope,float *gate){
    unsigned i=0;
    while(i<2&&phase>=g->notes[i+1].t)i++;
    const Knot a=g->notes[i],b=g->notes[i+1];
    const double h=b.t-a.t,t=(phase-a.t)/h,u=t*t,v=u*t;
    *slope=6*t*(1-t)*(b.x-a.x)/h+(3*u-4*t+1)*a.m+(3*u-2*t)*b.m;
    *gate=1;
    for(i=0;i<g->count;i++)if(phase>=g->cuts[i][0]&&phase<g->cuts[i][1])*gate=0;
    return (2*v-3*u+1)*a.x+(v-2*u+t)*h*a.m+(-2*v+3*u)*b.x+(v-u)*h*b.m;
}
void sl_render(SLCore *c,float *left,float *right,uint32_t frames){
    if(!left||!right)return;
    const double bps=getf(&c->bpm)/60., dphase=bps/c->hz;
    const float fader=getf(&c->fader);
    const float cut_gain=clampf((fader-.035f)/.095f,0,1);
    const double turnRate=atomic_load_explicit(&c->rpm,memory_order_relaxed)==45?.75:5./9.;
    const double motor=turnRate/(5./9.);
    const unsigned automatic=atomic_load_explicit(&c->auto_cut,memory_order_relaxed);
    if(automatic!=c->last_auto){c->last_auto=automatic;c->auto_phase=0;}
    const float aGain=(float)(1-exp(-1./(.00035*c->hz)));
    for(uint32_t i=0;i<frames;i++){
        if(!c->qleft){
            commands(c);
            const double target=clampd(c->anchor+c->hand*c->src/turnRate,0,c->frames-1);
            sc_plan(&c->sc,c->velocity,c->sc_gain,(target-c->cursor)/c->src,
                    motor,c->motor_on,c->touching||c->release_hold,cut_gain,c->hz);
            c->release_hold=0;
            c->qleft=SC_QUANTUM;
        }
        float gate=1;
        double x=c->cursor;
        const int using_pad=c->pad>=0;
        if(c->pad>=0){
            double slope;
            x=c->cue+c->src*gesture(&gestures[c->pad],c->phase,&slope,&gate);
            c->cursor=x;c->velocity=slope*bps;
            c->phase+=dphase;
            if(c->phase>=1){
                c->phase-=1;
                if(c->one_shot){
                    c->pad=-1;c->velocity=c->sc_gain=0;
                    c->sc.rate_to=c->sc.rate_step=c->sc.gain_to=c->sc.gain_step=0;
                }
            }

        }else{
            const double next=c->cursor+c->ratio*c->velocity;
            if(c->touching)c->cursor=clampd(next,0,c->frames-1);
            else c->cursor=wrap(next,c->frames);
            if(automatic==1){const double p=c->auto_phase*4;gate=p-floor(p)<.48;}
            if(automatic==2){const double p=c->auto_phase*8;gate=p-floor(p)<.74;}
        }
        if(using_pad){
            const double rate=fabs(c->velocity);
            const float level=rate>=1?1.f:log1pf(4*(float)rate)*.6213349f;
            c->gain+=aGain*(gate*cut_gain*level-c->gain);
            if(fabsf(c->gain)<1e-7f)c->gain=0;
            left[i]=.90f*c->gain*cubic(c->left,c->frames,x,0);
            right[i]=.90f*c->gain*cubic(c->right,c->frames,x,0);
        }else{
            c->gain+=aGain*(gate-c->gain);
            const double volume=c->sc_gain*c->gain;
            if(volume>1e-7){
                left[i]=(float)clampd(volume*sc_read(c->left,c->frames,x)+sc_dither(&c->sc),-1,1);
                right[i]=(float)clampd(volume*sc_read(c->right,c->frames,x)+sc_dither(&c->sc),-1,1);
            }else left[i]=right[i]=0;
            c->velocity+=c->sc.rate_step;
            c->sc_gain+=c->sc.gain_step;
            if(c->qleft==1){c->velocity=c->sc.rate_to;c->sc_gain=c->sc.gain_to;}
        }
        --c->qleft;
        c->auto_phase+=dphase;if(c->auto_phase>=1)c->auto_phase-=1;
        c->rotation+=c->velocity*(5./9.)/c->hz;
        if(c->rotation<0)c->rotation+=1;
        if(c->rotation>=1)c->rotation-=1;
    }
    setf(&c->pos_ui,(float)clampd(wrap(c->cursor,c->frames)/(c->frames-1),0,1));
    setf(&c->rot_ui,(float)c->rotation);
}
