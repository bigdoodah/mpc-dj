#pragma once
#include "five_types.h"
#include <errno.h>
#include <fcntl.h>
#include <time.h>
#define DJ_SIZE (48000*48)
#define DJ_GEST 16384
#define DJ_DELAY 48000
typedef struct {
    float *buf,*dry;
    unsigned write,used,mark,available,start,n,hist,hop,mark_hist;
    float rate;
    Stroke motion[DJ_GEST];
    float meter[DJ_GEST];
    float peak;
} Clip;
typedef struct {
    Mix m;
    Clip clips[2];
    unsigned live,frozen,preview,preview_on,bars;
    int fx,kit,synced,listen,slipping,job,playing,sequence,beat,trace_step;
    float amount,delay[DJ_DELAY][2],low[2],clock_bpm,manual;
    unsigned delay_at,delay_count;
    int transport,seen,followed,internal,freeze_return;int memory,edit_index,playing_slot,holdfx,wheel,trim,dry,queued,clock_ok;
    double ppq,quant_due,fx_age;
    int repeat_pos,repeat_len;
    unsigned noise;
    double ghost,custom_at,sequence_at;
    unsigned revision;
    char directory[4096],msg[48];
} Studio;
static Mix defaults(void){
    Mix m={.fav={1,3,5,6,11,12,18,8,26,16,31,78,58,57,79,71},
           .momentum=.65f,.sensitivity=.8f};
    m.follow=1;m.rate=1;
    for(int i=0;i<8;i++)m.edit[i]=(Edit){.to=1,.depth=1,.color=i};
    for(int i=0;i<16;i++)m.speed[i]=m.gate[i]=m.len[i]=1;
    return m;
}
static void init_studio(Studio*v,const char*dir){
    v->m=defaults();v->bars=2;v->amount=.35f;v->kit=1;v->manual=100;
    v->beat=-1;
    if(dir)snprintf(v->directory,sizeof v->directory,"%s",dir);
    for(int i=0;i<2;i++){v->clips[i].buf=calloc((size_t)DJ_SIZE*2,sizeof(float));v->clips[i].dry=calloc((size_t)DJ_SIZE*2,sizeof(float));}
    strcpy(v->msg,"Ready");
}
static void tell(Studio*v,const char*s){snprintf(v->msg,sizeof v->msg,"%.23s",s);v->revision++;}
static void fresh(Clip*c){c->write=c->used=c->mark=c->available=c->hist=c->mark_hist=c->hop=c->n=0;c->peak=0;}
static void stop_custom(Studio*v){v->queued=v->playing=v->sequence=v->listen=v->preview_on=v->slipping=0;}
static void push_clip(Studio*v,int rate,float*l,float*r,double x,double amplitude,int live,float dl,float dr){
    if(v->preview_on&&v->frozen){
        Clip*c=&v->clips[v->live^1];unsigned i=(c->start+v->preview)%DJ_SIZE;
        float*audio=v->dry&&c->dry?c->dry:c->buf;*l=audio[2*i];*r=audio[2*i+1];
        if(++v->preview>=c->n)v->preview_on=0;
        return;
    }
    Clip*c=&v->clips[v->live];
    if(!c->buf||rate<8000||rate>192000)return;
    if(c->rate!=rate){fresh(c);c->rate=rate;}
    if(!c->used&&!live)return;
    unsigned w=c->write;
    if(c->dry){c->dry[2*w]=dl;c->dry[2*w+1]=dr;}c->buf[2*w]=*l;c->buf[2*w+1]=*r;
    if(++c->write==DJ_SIZE)c->write=0;
    if(c->used<DJ_SIZE)c->used++;
    float p=fabsf(*l)+fabsf(*r);if(p>c->peak)c->peak=p;
    if(++c->hop>=(unsigned)rate/250){
        c->motion[c->hist]=(Stroke){(float)x,(float)amplitude};
        c->meter[c->hist]=c->peak*.5f;c->peak=0;c->hop=0;c->hist=(c->hist+1)%DJ_GEST;
    }
    if(live||p>.0001f){c->mark=c->write;c->available=c->used;c->mark_hist=c->hist;}
    else if(c->used==DJ_SIZE&&c->available)c->available--;
}
static int freeze_clip(Studio*v,float bpm){
    if(v->job==1){tell(v,"Export in progress");return 0;}
    Clip*c=&v->clips[v->live];
    if(!c->buf||!v->clips[v->live^1].buf){tell(v,"Capture memory low");return 0;}
    if(!c->available){tell(v,"Play something first");return 0;}
    unsigned need=(unsigned)lrint(240.*(1u<<v->bars)*c->rate/bpm);
    c->n=need<c->available?need:c->available;
    c->start=(c->mark+DJ_SIZE-c->n)%DJ_SIZE;
    v->live^=1;v->frozen=1;v->preview_on=0;fresh(&v->clips[v->live]);
    tell(v,c->n<need?"Short clip captured":"Captured");return 1;
}
static unsigned hist_count(const Clip*c){
    unsigned h=c->rate>=8000?(unsigned)c->rate/250:1;
    unsigned n=c->n/h;return n>=DJ_GEST?DJ_GEST-1:n;
}
static float bin_level(const Clip*c,unsigned i){
    unsigned n=hist_count(c),a=i*n/32,b=(i+1)*n/32;
    float peak=0;
    for(unsigned j=a;j<b;j++){float z=c->meter[(DJ_GEST+c->mark_hist-n+j)%DJ_GEST];if(z>peak)peak=z;}
    return fminf(1,sqrtf(peak)*1.35f);
}
static void make_stroke(Studio*v,float bpm){
    if(!v->frozen&&!freeze_clip(v,bpm))return;
    Clip*c=&v->clips[v->live^1];unsigned n=hist_count(c);
    if(n<2){tell(v,"Capture a longer cut");return;}
    unsigned first=(DJ_GEST+c->mark_hist-n)%DJ_GEST;
    Mix*m=&v->m;int slot=v->memory-1;
    int count=n>DJ_PTS?DJ_PTS:(int)n;
    Stroke*tr=slot<0?m->trace:m->extra[slot].trace;
    float length=fminf(32,c->n*bpm/(60.f*c->rate));
    if(slot<0){m->length=length;m->count=count;}else{m->extra[slot].length=length;m->extra[slot].count=count;}
    float origin=1.e10f; for(unsigned j=0;j<n;j++){Stroke sample=c->motion[(first+j)%DJ_GEST];if(sample.gain>.0001f&&sample.pos<origin)origin=sample.pos;}if(origin>9.e9f)origin=c->motion[first].pos;
    for(int i=0;i<count;i++){
        unsigned at=first+(unsigned)i*(n-1)/(count-1);
        Stroke z=c->motion[at%DJ_GEST];z.pos=fmaxf(0,z.pos-origin);tr[i]=z;
    }
    tell(v,"Gesture saved");
}
static inline void fx_tick(Studio*v,float*a,int rate,double bpm){
    if(!v->fx)return;
    v->fx_age+=1./rate;
    if(v->fx==6){
        Clip*c=&v->clips[v->live];int repeat=(int)(rate*15./bpm);
        if(c->buf&&c->used>=(unsigned)repeat){
            unsigned at=(c->write+DJ_SIZE-repeat)%DJ_SIZE;
            for(int k=0;k<2;k++)a[k]+=v->amount*(c->buf[2*at+k]-a[k]);
        }return;
    }
    if(v->fx==8){
        v->noise=1664525*v->noise+1013904223;
        float dust=((int)(v->noise>>16)-32768)*.0000004f;
        for(int k=0;k<2;k++){
            v->low[k]+=.32f*(a[k]-v->low[k]);
            float worn=roundf(v->low[k]*192)/192+dust;
            a[k]+=v->amount*(worn-a[k]);
        }
        return;
    }
    if(v->fx>=4)return;
    int lag=(int)(rate*30./bpm);
    if(lag<1||lag>=DJ_DELAY)lag=DJ_DELAY-1;
    for(int ch=0;ch<2;ch++){
        float x=a[ch],y=x;
        if(v->fx==1){
            float prev=v->delay_count>=(unsigned)lag?v->delay[(v->delay_at+DJ_DELAY-lag)%DJ_DELAY][ch]:0;
            v->delay[v->delay_at][ch]=x+.43f*prev;y=x+prev*v->amount*.75f;
        }else{
            float f=.008f+.35f*(1-v->amount)*(1-v->amount);
            v->low[ch]+=f*(x-v->low[ch]);
            y=x+v->amount*((v->fx==2?v->low[ch]:x-v->low[ch])-x);
        }
        a[ch]=fminf(1,fmaxf(-1,y));
    }
    if(v->fx==1){v->delay_at=(v->delay_at+1)%DJ_DELAY;if(v->delay_count<DJ_DELAY)v->delay_count++;}
}

