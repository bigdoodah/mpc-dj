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
/* Invoke the same test input sequence against two actual package binaries.
 * Usage: runner original.so display-test.so (both with the same fixture WAV). */
static uint64_t total, nonzero;
static int frames_out, ordered;
static intptr_t host(Effect* a,int32_t op,int32_t i,intptr_t v,void*p,float f){
 (void)v;(void)p;
 if(op==0&&i==46)a->set(a,i,f); /* display notifications are harmless if echoed */
 return 1;
}
static void pair(Effect*a,Effect*b,int n){
 while(n>0){
  int take= n<193?n:193;
  float c[2][193],d[2][193],*x[]={c[0],c[1]},*y[]={d[0],d[1]};
  a->render(a,NULL,x,take);b->render(b,NULL,y,take);
  for(int i=0;i<take;i++)for(int j=0;j<2;j++){
   T(isfinite(c[j][i])&&isfinite(d[j][i]));
   nonzero+=fabsf(c[j][i])>1.e-5;
  }
  if(memcmp(c[0],d[0],take*sizeof(float))||memcmp(c[1],d[1],take*sizeof(float)))fprintf(stderr,"First differing block starts at frame %d\n",frames_out);
  T(!memcmp(c[0],d[0],take*sizeof(float))&&!memcmp(c[1],d[1],take*sizeof(float)));
  n-=take;total+=take;frames_out+=take;
 }
}
static void put(Effect*a,Effect*b,int id,float v){a->set(a,id,v);b->set(b,id,v);}
static void xy(Effect*a,Effect*b,double theta){
 put(a,b,48,.5f+.37f*(float)cos(theta));put(a,b,49,.5f+.37f*(float)sin(theta));
}
static void midi(Effect*a,Effect*b,int status,int id,int value){
 Midi m={.type=1,.byteSize=sizeof(Midi),.deltaFrames=(ordered++%25),.midiData={status,id,value,0}};
 Events s={.n=1,.events={&m,NULL}};
 T(a->dispatch(a,25,0,0,&s,0)==1&&b->dispatch(b,25,0,0,&s,0)==1);
}
int main(int argc,char**argv){
 T(argc==3);
 void*la=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL),*lb=dlopen(argv[2],RTLD_NOW|RTLD_LOCAL);
 T(la&&lb);
 Effect*(*mk_a)(Callback)=dlsym(la,"VSTPluginMain"),*(*mk_b)(Callback)=dlsym(lb,"VSTPluginMain");
 T(mk_a&&mk_b);
 Effect*a=mk_a(host),*b=mk_b(host);
 T(a&&b&&a!=b&&a->render!=b->render&&a->parameters==156&&b->parameters==156);
 for(int r=44100;r<=48000;r+=3900){
  a->dispatch(a,10,0,0,NULL,r);b->dispatch(b,10,0,0,NULL,r);
  put(a,b,2,0.f);put(a,b,151,.37f);put(a,b,36,1.f);pair(a,b,18000);
  float start=a->get(a,46);
  xy(a,b,-.11);pair(a,b,193);
  xy(a,b,.31);pair(a,b,2300);
  float forward=a->get(a,46);
  T(remainderf(forward-start,1.f)>.018f);
  xy(a,b,-.30);pair(a,b,3500);
  float reverse=a->get(a,46);
  T(remainderf(reverse-forward,1.f)<-.028f);
  /* Both tracks must match exactly before an actual lift. Wait out
   * the flick estimator with repeated stationary contact before comparing
   * the no-flick motor handoff too. */
  for(int k=0;k<16;k++){xy(a,b,-.30);pair(a,b,600);}
  put(a,b,48,.5f);put(a,b,49,.5f);pair(a,b,5500);
  put(a,b,37,1.f);pair(a,b,30000); /* brake and settle */
  put(a,b,151,.48f);midi(a,b,0xb0,3,127);midi(a,b,0xb0,23,120);pair(a,b,300);
  midi(a,b,0xb0,23,9);pair(a,b,1900);
  midi(a,b,0xb0,23,116);pair(a,b,6200);
  midi(a,b,0xb0,3,0);pair(a,b,5500);
  put(a,b,10,1.f);
  for(int pad=1;pad<=13;pad++){
   put(a,b,97,(float)pad/13.f);
   pair(a,b,r/4+200);
  }
  midi(a,b,0x90,47,100);put(a,b,36,1.f);pair(a,b,5200);
  midi(a,b,0x80,47,0);pair(a,b,6400);
 }
 T(nonzero>100000&&frames_out>300000);
 printf("PASS %llu stereo frames bit-identical for held scratching, stationary lifts, and one-shot pads at 44.1/48 kHz\n",(unsigned long long)total);
 a->dispatch(a,1,0,0,NULL,0);b->dispatch(b,1,0,0,NULL,0);
 dlclose(la);dlclose(lb);return 0;
}
