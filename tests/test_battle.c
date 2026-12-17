#define main legacy_main
#include "test_touch_midi.c"
#undef main
#include <stddef.h>
#undef T
#include "param_table.h"
#include "sc1000/routines.h"
#include "sc1000/battle.h"
#include "vs_project_state.h"
#define T(c) do{if(!(c)){fprintf(stderr,"Battle line %d: %s\n",__LINE__,#c);exit(2);}}while(0)
static void verify(Effect*e,int id,const char*name){
 char buf[64]={0};T(e->dispatch(e,7,id,0,buf,0));if(!strstr(buf,name))fprintf(stderr,"Got %s expected %s\n",buf,name);T(strstr(buf,name));
}
static void hit(Effect*e,int n){
 uint8_t m[]={0x90,n,100};cc(e,m);pump(e);m[0]=0x80;cc(e,m);pump(e);
}
int main(int argc,char**argv){
 T(argc>=3);void*lib=dlopen(argv[1],RTLD_NOW);T(lib);
 Effect*(*factory)(Master)=dlsym(lib,"VSTPluginMain");T(factory);
 Effect*e=factory(host),*r=factory(host);T(e&&r);
 if(argc==4){
  void*old=dlopen(argv[3],RTLD_NOW);T(old);
  Effect*(*prior)(Master)=dlsym(old,"VSTPluginMain");T(prior);
  Effect*f=prior(host);T(f&&f->version==1309);
  f->set(f,248,1);hit(f,24);void*data=NULL;
  intptr_t n=f->dispatch(f,23,0,0,&data,0);T(n==offsetof(vs_project_snapshot,ef));
  T(r->dispatch(r,24,0,n,data,0));f->set(f,162,1);f->set(f,36,1);
  for(int i=0;i<120;i++)pump(f);
  f->set(f,163,1);intptr_t sz=f->dispatch(f,23,0,0,&data,0);T(sz>n);
  T(r->dispatch(r,24,0,sz,data,0));hit(r,87);verify(r,204,"Grand Finale");
  T(r->dispatch(r,23,0,0,&data,0)==offsetof(vs_project_snapshot,cue_paths));f->dispatch(f,1,0,0,NULL,0);
  puts("PASS 1.3.9 project import with and without Take, A-D retained, legacy payload dropped");
 }
 e->dispatch(e,0,0,0,NULL,0);wait_ms(160);
 e->set(e,248,1);hit(e,24);verify(e,287,"24-119");
 e->set(e,10,.225f);verify(e,10,"85");
 for(int i=162;i<=170;i++){e->set(e,i,1);T(!e->get(e,i));}
 void *data=NULL;intptr_t n=e->dispatch(e,23,0,0,&data,0);T(n==offsetof(vs_project_snapshot,cue_paths));
 T(r->dispatch(r,24,0,n,data,0));
 for(int i=0;i<32;i++){
  const Battle*b=battle+i;
  for(int j=0;j<i;j++)T(strcmp(b->score,battle[j].score));
  for(int j=0;j<b->beats;j++){
   int sum=0,last=0;const DJStroke*s=cells[(unsigned char)b->score[j]];
   for(int k=0;k<12&&s[k].ticks;k++){sum+=s[k].ticks;last=s[k].ms;}
   T(sum==24&&last==0);
  }
  hit(r,88+i);verify(r,204,b->name);
  e->set(e,289+i,1);verify(e,204,b->name);
  int left=(int)(44100.*60*b->beats/85)-1;double energy=0;
  while(left>0){
   int count=left<256?left:256;float l[256],rt[256],*out[]={l,rt};e->render(e,NULL,out,count);
   for(int j=0;j<count;j++){T(isfinite(l[j])&&isfinite(rt[j]));energy+=fabs(l[j]);}
   left-=count;
  }
  T(energy>1);verify(e,204,b->name);pump(e);verify(e,204,"Manual");
 }
 wait_ms(100);e->dispatch(e,1,0,0,NULL,0);
 FILE*f=fopen(argv[2],"rb");T(f);unsigned char m[3];int i=0;
 while(fread(m,1,3,f)==3){
  T(i<32&&m[0]==191&&m[1]==85&&(m[2]&63)==i+1);
  cc(r,m);pump(r);verify(r,204,battle[i++].name);
 }
 T(i==32);fclose(f);r->dispatch(r,1,0,0,NULL,0);
 puts("PASS 32 distinct E/F scores, valid strokes, audio, duration at 85 BPM, project recall, physical pads and CC85 capture/replay");
 return 0;
}
