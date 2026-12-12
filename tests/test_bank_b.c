#include "engine.h"
#include "../native/vs_project_state.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>
static const mpc_engine_t *e;
static void *d;
static const int notes[]={52,53,55,57,59,60,62,64,65,67,69,71,72,74,76,77};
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
int main(int argc,char**argv){
 assert(argc>=2);e=mpc_engine();d=e->create(argv[1]);assert(d);
 FILE*f=argc>2?fopen(argv[2],"wb"):NULL;
 const char*names[]={"Flare","Reverse Stab","2Click Flare","Orbit","Boomerang","Scribble","3Click Flare","Double Chirp","Chirp Flare","Delayed Flare","Double Tear","Crab Orbit","Triplet Chop","Autobahn Mix","Chirp Orbit","Stab Tear Flare"};
 e->set_param(d,"tempo","100");e->set_param(d,"deck_play","On");render(16000,NULL);
 e->set_param(d,"deck_stop","On");e->set_param(d,"hot_store","On");hit(36,100);
 for(int j=0;j<16;j++){
  hit(36,100);hit(notes[j],110);hit(notes[j],0);
  assert(readout("active_gesture",names[j]));
  assert(render(25500,f)>10000);
  if(j>=13)assert(readout("active_gesture",names[j]));
  render(27420,f);assert(readout("active_gesture","Manual"));
 }
 if(f)fclose(f);
 hit(52,100);assert(render(900,NULL)>0);
 hit(45,100);render(300,NULL);assert(render(500,NULL)==0);
 assert(readout("active_gesture","Flare"));hit(45,0);assert(render(1500,NULL)>0);
 e->set_param(d,"bank_b_start","On");hit(45,100);assert(readout("bank_b_status","RETRY B01"));
 hit(101,100);hit(101,110);assert(readout("bank_b_status","RETRY B02"));
 e->set_param(d,"bank_b_cancel","On");assert(readout("bank_b_status","DEFAULT"));
 e->set_param(d,"bank_b_start","On");
 for(int j=0;j<16;j++)hit(101+j,100);
 assert(readout("bank_b_status","LEARNED"));
 vs_project_snapshot snap={0};snap.version=VS_SNAPSHOT_VERSION;vs_snapshot_sources(d,&snap);
 e->destroy(d);d=e->create(argv[1]);vs_restore_sources(d,&snap);
 for(int j=0;j<16;j++){hit(101+j,100);assert(readout("active_gesture",names[j]));}
 e->destroy(d);puts("PASS 16 Bank B gestures, nonzero audio, timing, A13 silence and release, Learn B conflicts, cancel and project recall");
}
