#define _POSIX_C_SOURCE 200809L
#include <math.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <dlfcn.h>
#include <time.h>
#include "../native/vs_project_state.h"
#define T(c) do{if(!(c)){fprintf(stderr,"SC1000 MPC VST2 failure L%d: %s\n",__LINE__,#c);exit(2);}}while(0)
typedef struct Effect Effect;
typedef intptr_t (*Callback)(Effect*,int32_t,int32_t,intptr_t,void*,float);
struct Effect {
 int32_t magic;Callback dispatch;void(*process)(Effect*,float**,float**,int32_t);
 void(*set)(Effect*,int32_t,float);float(*get)(Effect*,int32_t);
 int32_t programs,parameters,inputs,outputs,flags;intptr_t r1,r2;
 int32_t latency,quality,offq;float io;void*object,*user;int32_t id,version;
 void(*render)(Effect*,float**,float**,int32_t);
};
typedef struct{int32_t type,byteSize,deltaFrames,flags,noteLength,noteOffset;uint8_t midiData[4];char rest[4];}Midi;
typedef struct{int32_t n;intptr_t reserved;const void* events[2];}Events;
static intptr_t host(Effect*a,int32_t op,int32_t i,intptr_t v,void*p,float f){(void)a;(void)op;(void)i;(void)v;(void)p;(void)f;return 1;}
static double block(Effect*e,int n){float l[128],r[128],*o[2]={l,r};double sum=0.;e->render(e,NULL,o,n);
 for(int i=0;i<n;i++){T(isfinite(l[i])&&isfinite(r[i]));sum+=fabsf(l[i])+fabsf(r[i]);}return sum;}
static double signal(Effect*e,int blocks){double x=0.;for(int i=0;i<blocks;i++)x+=block(e,128);return x;}
static int is(Effect*e,int index,const char*expect){
 char b[64]={0};e->dispatch(e,7,index,0,b,0);
 return strstr(b,expect)!=NULL;
}
static int wait_for(Effect*e,int i,const char*x){
 for(int tries=0;tries<250;tries++){
   if(is(e,i,x))return 1;
   block(e,128);struct timespec t={0,4000000};nanosleep(&t,NULL);
 }
 char b[64]={0};e->dispatch(e,7,i,0,b,0);fprintf(stderr,"UI %d: %s != %s\n",i,b,x);return 0;
}
static void midi(Effect*e,int status,int n,int vel,int delta){
 Midi m={.type=1,.byteSize=sizeof(Midi),.deltaFrames=delta,.midiData={status,n,vel,0}};
 Events s={.n=1,.events={&m,NULL}};
 T(e->dispatch(e,25,0,0,&s,0)==1);
 block(e,128);
}
static void note(Effect*e,int n,int vel,int delta){midi(e,0x90,n,vel,delta);}
static void cc(Effect*e,int n,int val){midi(e,0xb0,n,val,17);}
static void check_new_controls(Effect*e){
 // A separate seek control is sample-timed and does not emulate a scratch.
 T(e->dispatch(e,26,151,0,NULL,0)==1);
 cc(e,24,127);T(e->get(e,151)>.9999f);
 cc(e,24,31);T(fabsf(e->get(e,151)-31.f/127.f)<.00001f);
 T(e->get(e,2)==0.f && signal(e,1)==0.);
 for(int i=0;i<4;i++){
   char buf[32];snprintf(buf,sizeof buf,"MIDI %d",60+i);T(is(e,152+i,buf));
   const float at=(i+1)*.17f;
   e->set(e,151,at);cc(e,14,127);note(e,60+i,100,15);
   e->set(e,151,0.f);note(e,60+i,0,19);T(e->get(e,151)<.00001f);
   note(e,60+i,100,19);T(fabsf(e->get(e,151)-at)<.0001f);
 }
 // Absolute wheel movement crosses its seam in the short direction.
 e->set(e,151,.45f); cc(e,3,127); cc(e,23,121);
 const float start=e->get(e,46),head=e->get(e,151);
 cc(e,23,8);
 T(signal(e,57)>1.);const float moved=e->get(e,46);
 T(remainderf(moved-start,1.f)>.09f && remainderf(moved-start,1.f)<.15f);
 T(e->get(e,151)>head+.035f);
 cc(e,23,116); T(signal(e,60)>1.);T(remainderf(e->get(e,46)-moved,1.f)<-.08f);
 cc(e,3,0); signal(e,300);
 T(e->get(e,2)==0.f);T(signal(e,8)==0.);
}
static Effect *spawn(Effect*(*factory)(Callback)){
 Effect*e=factory(host);T(e);
 T(e->magic==0x56737450 && e->id==0x566e5254 && e->version==1101 && e->parameters==182 && e->inputs==0 && e->outputs==2);
 T(e->dispatch(e,0,0,0,NULL,0)==1);
 e->dispatch(e,10,0,0,NULL,44100);
 return e;
}
int main(int argc,char**argv){
 T(argc==2 || argc==3);
 void*dl=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);
 if(!dl){fprintf(stderr,"%s\n",dlerror());return 1;}
 Effect*(*factory)(Callback)=dlsym(dl,"VSTPluginMain");T(factory);
 Effect*e=spawn(factory);
 T(is(e,39,"XY FALLBACK"));
 T(is(e,122,"BANK A: C0 MAJOR"));T(e->get(e,2)==0);
 int pitches[]={24,26,28,29,31,33,35,36,38,40,41,43,45,47,48,50};
 for(int i=0;i<16;i++){
   char text[32];snprintf(text,sizeof text,"A%02d = %d",i+1,pitches[i]);T(is(e,123+i,text));
 }
 check_new_controls(e);
 T(wait_for(e,18,"Digs"));
 e->set(e,90,1.f);T(wait_for(e,150,"Digs"));
 T(wait_for(e,18,"clip.wav"));
 e->set(e,90,1.f);
 T(wait_for(e,16,"Select Audition or Load"));
 T(is(e,31,"1.wav"));
 e->set(e,145,1.f);T(wait_for(e,16,"Auditioning"));
 T(signal(e,32)>1.);
 T(is(e,31,"1.wav"));
 e->set(e,146,1.f);T(signal(e,8)==0.);
 e->set(e,147,1.f);T(wait_for(e,16,"Folder pinned"));
 e->set(e,24,1.f);T(wait_for(e,18,"Digs"));
 e->set(e,148,1.f);T(wait_for(e,150,"Digs"));
 e->set(e,28,1.f);T(wait_for(e,31,"clip.wav"));
 T(signal(e,8)==0.);
 note(e,24,100,1);T(is(e,97,"Baby"));T(signal(e,30)>1.);
 note(e,47,100,1);T(e->get(e,139)>.5f);T(signal(e,40)<.1);
 note(e,47,0,3);T(e->get(e,139)<.5f);
 note(e,24,0,1);T(is(e,97,"Baby"));
 signal(e,225);T(is(e,97,"Manual"));
 note(e,50,100,1);T(is(e,83,"On"));T(signal(e,20)>1.);
 note(e,50,0,3);T(is(e,83,"Off"));T(signal(e,100)==0.);
 note(e,48,100,1);
 // Same touched circle as the browser, through the XY parameters and real VST2 float output.
 double sum=0.;
 for(int i=0;i<420;i++){
    const double t=i*128./44100.;
    const double a=t<.12?0.: .38*(1.-cos((t-.12)*6.283185307179586/.55));
    e->set(e,48,.5f+.37f*cos(a));e->set(e,49,.5f+.37f*sin(a));
    sum+=block(e,128);
 }
 T(sum>20.);
 e->set(e,48,.5f);e->set(e,49,.5f);
 T(signal(e,10)>1.); /* audible coast after an explicit lift */
 signal(e,1050);T(signal(e,25)==0.);
 // Host changes rate. The same arm64 voice runs and settles again.
 e->dispatch(e,10,0,0,NULL,48000);e->set(e,36,1.f);T(signal(e,48)>1.);
 e->set(e,37,1.f);signal(e,420);T(signal(e,12)<.1);
 if(argc==3){
   e->set(e,91,1.f);
   T(wait_for(e,17,"video.mp4"));
   e->set(e,28,1.f);T(wait_for(e,31,"video.mp4"));
   note(e,50,100,1);T(signal(e,32)>1.);note(e,50,0,1);
 }
 void*chunk=NULL;intptr_t size=e->dispatch(e,23,0,0,&chunk,0);
 T(size==(intptr_t)sizeof(vs_project_snapshot));
 const vs_project_snapshot *snapshot=chunk;
 T(!snapshot->bank_a_custom && !memcmp(snapshot->bank_a_note,(unsigned char[]){24,26,28,29,31,33,35,36,38,40,41,43,45,47,48,50},16));
 Effect*next=spawn(factory);
 T(next->dispatch(next,24,0,size,chunk,0)==1);
 T(wait_for(next,31,argc==3?"video.mp4":"clip.wav"));
 T(wait_for(next,150,"Digs"));
 // Learning both a Bank A note and a CUT note must relocate affected cues.
 next->set(next,119,1.f);
 note(next,60,100,0);note(next,88,100,0);
 for(int i=0;i<14;i++)note(next,92+i,100,0);
 next->set(next,140,1.f);note(next,61,100,0);
 T(is(next,152,"MIDI 89"));T(is(next,153,"MIDI 90"));
 T(is(next,154,"MIDI 62"));T(is(next,155,"MIDI 63"));
 next->set(next,151,.53f);cc(next,14,127);note(next,89,100,0);
 next->set(next,151,.21f);note(next,61,100,0);T(next->get(next,139)>.5f);
 note(next,61,0,0);T(next->get(next,139)<.5f);
 T(fabsf(next->get(next,151)-.21f)<.0001f);
 note(next,89,100,0);T(fabsf(next->get(next,151)-.53f)<.0001f);
 note(next,60,100,0);T(is(next,97,"Baby"));note(next,60,0,0);
 T(is(next,97,"Baby"));signal(next,225);T(is(next,97,"Manual"));
 e->dispatch(e,1,0,0,NULL,0);next->dispatch(next,1,0,0,NULL,0);dlclose(dl);
 puts("PASS VST2 SC1000 engine, XY platter, Bank A gates, preview, load, Places favorite and folder recall, 48k host, project recall, MIDI angle, seek and conflict-free cues.");
 return 0;
}
