#define _POSIX_C_SOURCE 200809L
#include "scratch_midi.h"
#include "sc1000/automation.h"
#include <dlfcn.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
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
enum {PROFILE=171,TARGET,LEARN,CLEAR,SAVE,CANCEL,MODE,SENS,INVERT,STATUS,BINDING};
#define T(c) do{if(!(c)){fprintf(stderr,"DJ VST line %d: %s\n",__LINE__,#c);exit(2);}}while(0)
static intptr_t host(Effect*e,int32_t op,int32_t i,intptr_t v,void*p,float x){
 (void)e;(void)op;(void)i;(void)v;(void)p;(void)x;return 1;
}
static void wait_ms(int ms){const struct timespec ts={ms/1000,(ms%1000)*1000000L};nanosleep(&ts,NULL);}
static void pump(Effect*e,int n){
 float l[512],r[512],*o[]={l,r};
 while(n>0){int take=n>512?512:n;e->render(e,NULL,o,take);n-=take;}
}
static void midi(Effect*e,int s,int n,int v,int offset){
 Midi m={.type=1,.byteSize=sizeof m,.deltaFrames=offset,.midiData={s,n,v,0}};
 Events x={.count=1,.events={&m,NULL}};T(e->dispatch(e,25,0,0,&x,0)==1);
}
static void send(Effect*e,int s,int n,int v){midi(e,s,n,v,0);pump(e,128);}
static int display(Effect*e,int i,const char *label){
 char out[24]={0};T(e->dispatch(e,7,i,0,out,0)==1);
 if(strcmp(out,label)){fprintf(stderr,"Display expected '%s', got '%s'\n",label,out);return 0;}
 return 1;
}
static void learn(Effect*e,int target,int s,int n,int v,const char*label){
 e->set(e,TARGET,target/9.f);e->set(e,LEARN,1);
 T(display(e,STATUS,"Move / press control"));
 send(e,s,n,v);T(display(e,BINDING,label));
 T(display(e,STATUS,"Assigned / save profile"));
 if(target!=0&&target!=2)send(e,s,n,0);
}
int main(int argc,char**argv){
 T(argc==4);
 void*lib=dlopen(argv[1],RTLD_NOW),*before=dlopen(argv[3],RTLD_NOW|RTLD_LOCAL);T(lib&&before);
 Effect*(*factory)(Master)=dlsym(lib,"VSTPluginMain");T(factory);
 Effect*(*oldfactory)(Master)=dlsym(before,"VSTPluginMain");T(oldfactory);
 Effect*e=factory(host),*old=oldfactory(host);
 T(e&&old&&old->version==1000&&e->version==1401&&e->id==old->id&&old->parameters==171&&e->parameters==331);
 for(int i=0;i<171;i++){
   char a[24]={0},b[24]={0};T(e->dispatch(e,8,i,0,a,0)&&old->dispatch(old,8,i,0,b,0)&&!strcmp(a,b));
   T(e->dispatch(e,26,i,0,NULL,0)==old->dispatch(old,26,i,0,NULL,0));
 }
 void *state=NULL;intptr_t len=old->dispatch(old,23,0,0,&state,0);
 T(len>0&&e->dispatch(e,24,0,len,state,0));T(e->dispatch(e,23,0,0,&state,0)==len);
 T(old->dispatch(old,24,0,len,state,0));
 old->dispatch(old,1,0,0,NULL,0);dlclose(before);
 e->dispatch(e,0,0,0,NULL,0);wait_ms(100);
 e->set(e,TARGET,1.f/9.f);e->set(e,LEARN,1);
 send(e,0xbf,VS_CC_PLAY,127);T(e->get(e,2)>.95f);
 T(display(e,STATUS,"Move / press control"));T(display(e,BINDING,"Not assigned"));
 send(e,0xbf,VS_CC_STOP,127);T(e->get(e,2)<.05f);
 e->set(e,CANCEL,1);T(display(e,STATUS,"Learn cancelled"));
 learn(e,0,0xb2,56,1,"CH 3 / CC 56");e->set(e,MODE,.25);
 learn(e,1,0x92,88,127,"CH 3 / Note 88");
 learn(e,2,0xb2,57,62,"CH 3 / CC 57");
 learn(e,3,0x92,89,1,"CH 3 / Note 89");
 learn(e,4,0xb2,58,127,"CH 3 / CC 58");
 for(int i=0;i<4;i++){
   char label[24];snprintf(label,sizeof label,"CH 3 / Note %d",90+i);
   learn(e,5+i,0x92,90+i,100,label);
 }
 learn(e,9,0x92,94,100,"CH 3 / Note 94");
 e->set(e,TARGET,2.f/9.f);e->set(e,LEARN,1);send(e,0xb2,56,1);
 T(display(e,STATUS,"Already assigned"));T(display(e,BINDING,"CH 3 / CC 57"));e->set(e,CANCEL,1);
 T(e->get(e,2)<.05f);
 midi(e,0x92,89,20,400);pump(e,300);T(e->get(e,2)<.05f);pump(e,128);T(e->get(e,2)>.95f);
 send(e,0x82,89,77);send(e,0xb2,58,127);T(e->get(e,2)<.05f);send(e,0xb2,58,0);
 e->set(e,151,.43f);send(e,0x92,94,100);T(e->get(e,151)<.005f);send(e,0x82,94,0);
 for(int i=0;i<4;i++){
   e->set(e,151,.25f+i*.1f);e->set(e,84,1);send(e,0x92,90+i,100);send(e,0x82,90+i,0);
   e->set(e,151,.99f);send(e,0x92,90+i,100);T(fabsf(e->get(e,151)-(.25f+i*.1f))<.002f);send(e,0x82,90+i,0);
 }
 send(e,0xb2,57,127);T(e->get(e,7)>.95f);
 e->set(e,151,.45f);send(e,0xb2,56,4);pump(e,800);T(fabsf(e->get(e,151)-.45f)<.005f);
 send(e,0x92,88,127);
 for(int i=0;i<10;i++){send(e,0xb2,56,4);pump(e,600);}
 float forward=e->get(e,151);T(forward>.465f);
 send(e,0xb2,57,0);T(e->get(e,7)<.01f);
 for(int i=0;i<6;i++){send(e,0xb2,56,122);pump(e,600);}
 float reverse=e->get(e,151);T(reverse+.015f<forward);
 send(e,0x82,88,80);pump(e,1200);T(e->get(e,151)<reverse-.003f); /* backspin coast */
 e->set(e,INVERT,1);e->set(e,SENS,(2.f-.125f)/7.875f);
 e->set(e,SAVE,1);wait_ms(80);T(display(e,STATUS,"Profile saved"));
 e->set(e,PROFILE,1.f/3.f);T(display(e,BINDING,"Not assigned"));
 learn(e,0,0xe4,0,64,"CH 5 / Pitch bend");e->set(e,MODE,1);
 e->set(e,SAVE,1);
 /* Absolute deltas with no separate touch: first packet sets a baseline,
  * later movement grabs, then coasts through the 48 ms inferred lift. */
 e->set(e,151,.48f);send(e,0xe4,0,60);T(fabsf(e->get(e,151)-.48f)<.003f);
 for(int i=61;i<73;i++){send(e,0xe4,0,i);pump(e,450);}
 float before_lift=e->get(e,151);T(before_lift>.49f);
 pump(e,3500);T(e->get(e,151)>before_lift+.004f);
 e->dispatch(e,1,0,0,NULL,0);
 FILE*f=fopen(argv[2],"rb");T(f);
 unsigned char msg[3];unsigned buttons=0;int grab=0,lift=0,plus=0,minus=0,cut=0,anchors=0,play=0,stop=0,coast=0,hot_store=0;
 while(fread(msg,1,3,f)==3){
    T(msg[0]==0xbf);
    if(msg[1]>=VS_CC_PLAY&&msg[1]<=VS_CC_HOT4)buttons|=1u<<(msg[1]-VS_CC_PLAY);
    if(msg[1]==VS_CC_MOTOR&&msg[2]==VS_MOTOR_PLAY){play++;buttons|=1;}
    if(msg[1]==VS_CC_MOTOR&&msg[2]==VS_MOTOR_STOP){stop++;buttons|=2;}
    if(msg[1]>=VS_CC_HOT1&&msg[1]<=VS_CC_HOT4&&msg[2]==126)hot_store++;
    if(msg[1]==VS_CC_GRAB){if(msg[2])grab++;else lift++;}
    if(msg[1]==VS_CC_RATE_HI&&msg[2]>66)plus++;
    if(msg[1]==VS_CC_RATE_HI&&msg[2]<61)minus++;
    if(msg[1]==VS_CC_LIFT_HI&&(msg[2]<61||msg[2]>66))coast++;
    if(msg[1]==VS_CC_FADER&&msg[2]==0)cut++;
    if(msg[1]==VS_CC_START_HI&&msg[2]>50&&msg[2]<63)anchors++;
 }
 fclose(f);T(buttons==127&&grab==2&&lift==2&&plus&&minus&&cut&&anchors==2&&play==1&&stop==1&&coast==2&&hot_store==4);
 e=factory(host);T(e);e->set(e,TARGET,0);
 T(display(e,BINDING,"CH 3 / CC 56"));T(display(e,MODE,"Relative Twos"));T(display(e,SENS,"2.00x"));T(e->get(e,INVERT)>.95f);
 e->set(e,151,.5f);send(e,0x92,88,100);
 for(int i=0;i<7;i++){send(e,0xb2,56,4);pump(e,600);}
 T(e->get(e,151)<.47f);send(e,0x82,88,0);
 e->set(e,PROFILE,1.f/3.f);T(display(e,BINDING,"CH 5 / Pitch bend"));
 e->set(e,CLEAR,1);T(display(e,BINDING,"Not assigned"));
 /* Numark channel-16 crossfader is opt-in. Capture CCs stay on their
  * original route even when this controller exception is active. */
 e->set(e,TARGET,0.f);e->set(e,LEARN,1.f);
 send(e,0xbf,8,126);T(display(e,BINDING,"Not assigned"));
 e->set(e,CANCEL,1.f);
 learn(e,2,0xbf,8,64,"CH 16 / CC 8");
 send(e,0xbf,8,0);T(e->get(e,7)<.01f);
 send(e,0xbf,8,127);T(e->get(e,7)>.95f);
 send(e,0xbf,VS_CC_FADER,0);T(e->get(e,7)<.01f);
 send(e,0xbf,VS_CC_PLAY,127);T(e->get(e,2)>.95f);
 send(e,0xbf,VS_CC_STOP,127);T(e->get(e,2)<.05f);
 e->dispatch(e,1,0,0,NULL,0);dlclose(lib);
 puts("PASS v1.0 bidirectional project recall; on-screen learn, four-profile storage, jog forms, signed motion, coast, fader and seven sequenced commands");
}
