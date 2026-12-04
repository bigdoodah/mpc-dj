/* One round trip: perform, capture host lanes, replay from a different
 * cursor with no physical touch. This is not an MPC firmware test. */
#include "sc1000/automation.h"
#include <dlfcn.h>
#include <math.h>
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
typedef struct { int block,lane; float value; } Event;
static Event captured[256];
static int count,begins,ends,writing,block;
static float lanes[VS_AUTO_COUNT];
#define T(c) do{if(!(c)){fprintf(stderr,"AUTOMATION line %d: %s\n",__LINE__,#c);exit(2);}}while(0)
static intptr_t host(Effect*e,int32_t op,int32_t i,intptr_t v,void*p,float x){
 (void)v;(void)p;
 if(i>=VS_AUTO_FIRST&&i<VS_AUTO_FIRST+VS_AUTO_COUNT){
    if(op==43)begins++;
    if(op==44)ends++;
    if(op==0){
        T(writing&&count<256);
        captured[count++]=(Event){block,i,x};
        lanes[i-VS_AUTO_FIRST]=x;
        e->set(e,i,x); /* host automation echo must not alter live scratching */
    }
 }
 return 1;
}
static double pump(Effect*e){float l[128],r[128],*o[]={l,r};e->render(e,NULL,o,128);
 double sum=0.;for(int i=0;i<128;i++)sum+=fabsf(l[i])+fabsf(r[i]);return sum;}
static void xy(Effect*e,double angle){
 e->set(e,48,(float)(.5+.4*cos(angle*6.283185307179586)));
 e->set(e,49,(float)(.5+.4*sin(angle*6.283185307179586)));
}
int main(int argc,char**argv){
 T(argc==2);void *lib=dlopen(argv[1],RTLD_NOW);T(lib);
 Effect*(*factory)(Master)=dlsym(lib,"VSTPluginMain");T(factory);
 Effect*live=factory(host),*replay=factory(host);
 T(live&&replay&&live->parameters>=VS_AUTO_FIRST+VS_AUTO_COUNT);
 for(int k=0;k<VS_AUTO_COUNT;k++)T(live->dispatch(live,26,VS_AUTO_FIRST+k,0,NULL,0)==1);
 live->set(live,151,.40f);replay->set(replay,151,.78f);
 writing=1;
 int forward=0,reverse=0,muted=0,up=0;double signal=0.;
 for(block=0;block<150;block++){
    if(block<25&&!(block%4))xy(live,.107+.009*block);
    if(block>=25&&block<53&&!(block%4))xy(live,.32-.009*(block-24));
    if(block==22)live->set(live,7,0.f);
    if(block==33)live->set(live,7,1.f);
    if(block==54){live->set(live,48,.5f);live->set(live,49,.5f);}
    signal+=pump(live);
 }
 T(signal>20.&&count<45&&begins==VS_AUTO_COUNT&&ends==VS_AUTO_COUNT);
 T(captured[0].lane==VS_AUTO_FIRST+VS_AUTO_START&&fabsf(captured[0].value-.40f)<.001f);
 for(int i=0;i<count;i++){
    Event q=captured[i];
    if(q.lane==VS_AUTO_FIRST+VS_AUTO_RATE){forward|=q.value>.56f;reverse|=q.value<.44f;}
    if(q.lane==VS_AUTO_FIRST+VS_AUTO_FADER)muted|=q.value<.001f;
    if(q.lane==VS_AUTO_FIRST+VS_AUTO_GRAB)up|=q.value==0.f;
 }
 T(forward&&reverse&&muted&&up);
 writing=0;
 double played=0.,first=0.;
 float fh=0.,bh=0.;
 int idx=0;
 for(block=0;block<150;block++){
    while(idx<count&&captured[idx].block==block){
        Event q=captured[idx++];replay->set(replay,q.lane,q.value);
    }
    played+=pump(replay);
    if(block==0)first=replay->get(replay,151);
    if(block==23)fh=replay->get(replay,151);
    if(block==52)bh=replay->get(replay,151);
 }
 T(first>.39&&first<.41&&fh>first+.01&&bh<fh-.01&&played>20.);
 T(idx==count);
 live->dispatch(live,1,0,0,NULL,0);replay->dispatch(replay,1,0,0,NULL,0);dlclose(lib);
 printf("PASS native automation round trip: %d bounded events, sample anchor, signed speed, fader cut and release\n",count);
 return 0;
}
