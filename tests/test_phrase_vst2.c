#define _POSIX_C_SOURCE 200809L
#include "vs_project_state.h"
#include <dlfcn.h>
#include <math.h>
#include <time.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct Effect Effect;
typedef intptr_t (*Master)(Effect*,int32_t,int32_t,intptr_t,void*,float);
struct Effect{
 int32_t magic;Master dispatch;
 void(*process)(Effect*,float**,float**,int32_t);
 void(*set)(Effect*,int32_t,float);float(*get)(Effect*,int32_t);
 int32_t programs,parameters,inputs,outputs,flags;intptr_t r1,r2;
 int32_t latency,quality,offq;float io;void*object,*user;int32_t id,version;
 void(*render)(Effect*,float**,float**,int32_t);
};
typedef struct{int32_t type,byteSize,deltaFrames,flags,noteLength,noteOffset;uint8_t midiData[4],rest[4];} Midi;
typedef struct{int32_t count;intptr_t reserved;const void*events[2];} Events;
#define T(c) do{if(!(c)){fprintf(stderr,"PHRASE line %d: %s\n",__LINE__,#c);exit(2);}}while(0)
static int external_motion;
static intptr_t host(Effect*e,int32_t op,int32_t i,intptr_t v,void*p,float x){
 (void)e;(void)v;(void)p;(void)x;
 if(op==0&&i>=156&&i<162)external_motion++;
 return 1;
}
static double pump(Effect*e){float l[128],r[128],*o[]={l,r};e->render(e,NULL,o,128);
 double sum=0.;for(int i=0;i<128;i++)sum+=fabsf(l[i])+fabsf(r[i]);return sum;}
static void xy(Effect*e,double angle){
 e->set(e,48,(float)(.5+.4*cos(angle*6.283185307179586)));
 e->set(e,49,(float)(.5+.4*sin(angle*6.283185307179586)));
}
static void note(Effect*e,int n,int velocity,int offset){
 Midi m={.type=1,.byteSize=sizeof m,.deltaFrames=offset,.midiData={0x90,n,velocity,0}};
 Events x={.count=1,.events={&m,NULL}};T(e->dispatch(e,25,0,0,&x,0)==1);
}
static int contains(Effect*e,int i,const char*text){
 char s[48]={0};e->dispatch(e,7,i,0,s,0.f);return strstr(s,text)!=NULL;
}
static void transport_take(Effect*e){
 /* No platter input. Preroll must not consume take time. */
 e->set(e,162,1);
 for(int i=0;i<80;i++)pump(e);
 T(contains(e,167,"ARMED"));
 for(int pass=0;pass<2;pass++){
    if(pass){e->set(e,165,1);T(contains(e,167,"PLAYING"));}
    double first=0.,gap=0.,last=0.;
    for(int i=0;i<760;i++){
        if(!pass){
            if(i==0||i==610)e->set(e,36,1);
            if(i==100)e->set(e,37,1);
        }
        double energy=pump(e);
        if(i<100)first+=energy;
        if(i>=540&&i<610)gap+=energy;
        if(i>=610)last+=energy;
        if(i==1||i==600)T(contains(e,167,pass?"PLAYING":"RECORDING"));
    }
    T(first>10.&&gap<.01&&last>10.);
    if(!pass){
        e->set(e,163,1);T(contains(e,167,"SAVED"));
        e->set(e,37,1);
        for(int i=0;i<520;i++)pump(e);
        /* Cancelling an unused arm must leave this take intact. */
        e->set(e,162,1);pump(e);e->set(e,163,1);
    }
 }
 puts("PASS PLAY starts armed take, brake and restart replay without touch, unused arm preserves take");
}
int main(int argc,char**argv){
 T(argc==2||argc==3);void*lib=dlopen(argv[1],RTLD_NOW);T(lib);
 Effect*(*factory)(Master)=dlsym(lib,"VSTPluginMain");T(factory);
 Effect*e=factory(host);T(e&&e->parameters==248&&e->version==1306);
 Effect*transport=factory(host);T(transport);transport_take(transport);transport->dispatch(transport,1,0,0,NULL,0);
 e->set(e,151,.42f);e->set(e,162,1.f);
 T(contains(e,167,"ARMED"));for(int i=0;i<12;i++)T(pump(e)==0.);
 double captured=0.;
 for(int block=0;block<102;block++){
    if(block<25&&!(block%4))xy(e,.107+.009*block);
    if(block>=25&&block<53&&!(block%4))xy(e,.32-.009*(block-24));
    if(block==21)e->set(e,7,0.f);
    if(block==34)e->set(e,7,1.f);
    if(block==54){e->set(e,48,.5f);e->set(e,49,.5f);}
    captured+=pump(e);
 }
 T(captured>20.&&external_motion==0&&contains(e,167,"RECORDING"));
 e->set(e,163,1.f);T(contains(e,167,"SAVED"));
 e->set(e,166,1.f);note(e,24,100,0);pump(e);T(contains(e,167,"NOTE IN USE"));
 note(e,102,100,0);pump(e);T(contains(e,168,"MIDI 102"));
 void*state=NULL;const intptr_t size=e->dispatch(e,23,0,0,&state,0.f);
 T(state&&size>(intptr_t)sizeof(vs_project_snapshot)&&size<70000);
 unsigned char*copy=malloc((size_t)size);T(copy);memcpy(copy,state,(size_t)size);
 Effect*next=factory(host);T(next);
 copy[size-1]^=0x81;T(next->dispatch(next,24,0,size,copy,0.f)==0);
 copy[size-1]^=0x81;T(next->dispatch(next,24,0,size,copy,0.f)==1);
 T(contains(next,168,"MIDI 102"));
 double energy=0.,cut=0.;
 next->set(next,151,.81f);note(next,102,110,17);
 for(int i=0;i<102;i++){
    if(i==3)note(next,102,0,5); /* pad release must not stop the phrase */
    const double v=pump(next);
    if(i>=27&&i<=31)cut+=v;
    energy+=v;
 }
 T(energy>captured*.70&&energy<captured*1.30 && cut<.4);
 pump(next); /* the last 1-ms slice can straddle this audio block */
 for(int i=0;i<8;i++)T(pump(next)==0.);
 T(!contains(next,167,"PLAYING"));
 note(next,102,100,0);double repeat=0.;
 for(int i=0;i<105;i++)repeat+=pump(next);
 T(repeat>energy*.95&&repeat<energy*1.05);
 if(argc==3){
    Effect*empty=factory(host);T(empty);
    empty->dispatch(empty,0,0,0,NULL,0);
    const struct timespec pause={0,10000000};
    empty->set(empty,169,1);
    for(int i=0;i<200&&!contains(empty,170,"TAKE EMPTY");i++)nanosleep(&pause,NULL);
    T(contains(empty,170,"TAKE EMPTY"));
    empty->dispatch(empty,1,0,0,NULL,0);
    next->dispatch(next,0,0,0,NULL,0);
    next->set(next,169,1);
    for(int i=0;i<500&&!contains(next,170,"SAVED ");i++)nanosleep(&pause,NULL);
    T(contains(next,170,"SAVED "));
    char label[64]={0};
    next->dispatch(next,7,170,0,label,0.f);
    char path[1024];
    T(snprintf(path,sizeof path,"%s/%s",argv[2],label+6)>0);
    FILE*f=fopen(path,"rb");T(f);
    unsigned char h[44];T(fread(h,1,44,f)==44);
    T(!memcmp(h,"RIFF",4)&&!memcmp(h+8,"WAVEfmt ",8)&&!memcmp(h+36,"data",4));
    T(h[20]==1&&h[22]==2&&h[34]==24);
    T((h[24]+256*h[25])==44100);
    const unsigned bytes=(unsigned)h[40]+256u*h[41]+65536u*h[42]+16777216u*h[43];
    T(bytes>10000&&bytes%6==0);
    next->set(next,165,1);
    unsigned frames=bytes/6;
    for(unsigned at=0;at<frames;){
        unsigned n=frames-at;if(n>128)n=128;
        float l[128],r[128],*channels[]={l,r};
        next->render(next,NULL,channels,n);
        for(unsigned i=0;i<n;i++)for(unsigned ch=0;ch<2;ch++){
            unsigned char pcm[3];T(fread(pcm,1,3,f)==3);
            int32_t v=pcm[0]+256*pcm[1]+65536*pcm[2];
            if(v>=8388608)v-=16777216;
            T(fabs(channels[ch][i]-v/8388607.)<.000003);
        }
        at+=n;
    }
    T(fgetc(f)==EOF);fclose(f);
    puts("PASS WAV empty-slot guard and sample-by-sample comparison with Take Preview");
 }
 e->dispatch(e,1,0,0,NULL,0);next->dispatch(next,1,0,0,NULL,0);
 free(copy);dlclose(lib);
 printf("PASS phrase captured, cut retained, learned note replayed after project restore, repeat stable (%ld-byte serialized take)\n",(long)(size-sizeof(vs_project_snapshot)));
 return 0;
}
