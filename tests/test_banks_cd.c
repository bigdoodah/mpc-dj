#include "engine.h"
#include "../native/vs_project_state.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>
static const mpc_engine_t *e;
static void *d;
#include "../native/sc1000/routines.h"
static void hit(int n,int v){uint8_t m[]={0x90,n,v};e->midi(d,m,3);}
static int readout(const char*k,const char*s){char b[128];e->get_param(d,k,b,sizeof b);return strstr(b,s)!=NULL;}
static long render(int n,FILE*f){
 long sum=0;
 while(n>0){
  int16_t b[512];int count=n>256?256:n;
  e->render(d,b,count);if(f)fwrite(b,4,count,f);
  for(int j=0;j<2*count;j++)sum+=abs(b[j]);
  n-=count;
 }
 return sum;
}
const char *names[]={"Double Punch", "Pullback Tear", "Swing Chirps", "Split Return", "Crab Return", "Triplet Rise", "Swing Orbit", "Stutter Flare", "Chirp Mirror", "Reverse Crab", "Scribble Drag", "Stop Time", "Swing Doubles", "Flare Ladder", "Reverse Drag", "Stab Finish", "Autobahn Relay", "Triplet Orbit", "Scribble Switch", "Crab Counter", "Five Over Four", "Stutter Weave", "Flare Cascade", "Reverse Ladder", "Speed Break", "Orbit Exchange", "Drag to Sprint", "Cross Rhythm", "Cut Conversation", "Double Time", "Backspin Relay", "Grand Finale"};

int main(int argc,char**argv){
 assert(argc>=2);e=mpc_engine();d=e->create(argv[1]);assert(d);
 for(int i=0;i<32;i++){
   int sum=0;for(int k=0;k<10;k++)sum+=moves[i][k].ticks;assert(sum==24);
 }
 e->set_param(d,"tempo","100");e->set_param(d,"deck_play","On");render(16000,NULL);
 e->set_param(d,"deck_stop","On");e->set_param(d,"hot_store","On");hit(36,100);
 e->set_param(d,"bank_c_preset","On");e->set_param(d,"bank_d_preset","On");
 assert(readout("bank_c_status","C ON"));assert(readout("bank_d_status","D ON"));
 const int notes[]={79,81,83,84,86,88,89,91,93,95,96,98,100,101,103,105};
 for(int b=0;b<2;b++){
  FILE*f=argc==4?fopen(argv[2+b],"wb"):NULL;
  for(int j=0;j<16;j++){
   int i=j+16*b,n=b?108+j:notes[j];
   char key[32];snprintf(key,sizeof key,"pattern_tap%d",24+i);
   e->set_param(d,key,"On");assert(readout("active_gesture",names[i]));
   hit(36,100);hit(n,110);hit(n,0);assert(readout("active_gesture",names[i]));
   int len=26460*(b?(j<12?4:8):(j<8?1:2));
   assert(render(len-32,f)>10000);assert(readout("active_gesture",names[i]));
   render(32,f);render(120,NULL);assert(readout("active_gesture","Manual"));
   if(f){int16_t zero[8820]={0};fwrite(zero,2,8820,f);}
   hit(n,100);render(300,NULL);hit(45,100);render(200,NULL);
   assert(render(400,NULL)==0);hit(45,0);assert(render(22000,NULL)>0);
  }
  if(f)fclose(f);
 }
 e->set_param(d,"bank_d_start","On");hit(45,100);assert(readout("bank_d_status","RETRY D01"));
 hit(79,100);assert(readout("bank_d_status","RETRY D01"));
 hit(107,100);hit(107,100);assert(readout("bank_d_status","RETRY D02"));
 e->set_param(d,"bank_d_cancel","On");hit(123,100);assert(readout("active_gesture","Grand Finale"));
 e->set_param(d,"bank_d_start","On");for(int i=0;i<16;i++)hit(107+i,100);
 vs_project_snapshot snap={0};snap.version=VS_SNAPSHOT_VERSION;vs_snapshot_sources(d,&snap);
 e->destroy(d);d=e->create(argv[1]);vs_restore_sources(d,&snap);
 for(int i=0;i<16;i++){hit(107+i,100);assert(readout("active_gesture",names[16+i]));}
 hit(45,100);assert(readout("cut_pad","On"));hit(45,0);hit(52,100);assert(readout("active_gesture","Flare"));
 e->destroy(d);puts("PASS 32 C/D pads, duration, audio, A13 CUT, note conflicts, cancellation and recall");
}
