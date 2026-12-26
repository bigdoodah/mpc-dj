#define main prior_test
#include "test_touch_midi.c"
#undef main
#include "vs_project_state.h"
#include <stddef.h>
static void check(Effect*e,int i,const char*w){
 char text[80]={0};
 for(int k=0;k<300;k++){
    pump(e);e->dispatch(e,7,i,0,text,0);if(strstr(text,w))return;wait_ms(5);
 }
 fprintf(stderr,"%d expected %s got %s\n",i,w,text);exit(1);
}
static void tap(Effect*e,int i){e->set(e,i,1);pump(e);e->set(e,i,0);}
static void cue(Effect*e,int i){tap(e,i<4?85+i:182+i-4);}
static void note(Effect*e,int n){uint8_t m[]={0x90,n,100};cc(e,m);pump(e);m[0]=0x80;cc(e,m);pump(e);}
static void pos(Effect*e,float p){
 if(fabs(e->get(e,151)-p)>.003){fprintf(stderr,"position %f expected %f\n",e->get(e,151),p);exit(1);}
}
int main(int argc,char**argv){
 T(argc==3);void*lib=dlopen(argv[1],RTLD_NOW);if(!lib)puts(dlerror());T(lib);
 Effect*(*factory)(Master)=dlsym(lib,"VSTPluginMain");T(factory);
 Effect*e=factory(host);T(e&&e->id==0x566e5254);check(e,18,"1.wav");
 printf("Version %d, %d parameters, ID %x\n",e->version,e->parameters,e->id);
 if(argv[2][0]=='s'){
 T(e->parameters==357&&e->version==1500);tap(e,248);note(e,24);
 e->set(e,10,.225);e->set(e,7,.87);
 for(int i=0;i<8;i++){e->set(e,151,.05f*(i+1));e->set(e,84,1);cue(e,i);}
 for(int j=0;j<=1;j++){
  if(j)for(int i=0;i<8;i++){
   char wav[24];snprintf(wav,sizeof wav,"cue%d.wav",i+1);
   e->set(e,149,(i+2)/255.f);check(e,17,wav);tap(e,331+i);check(e,347+i,wav);
   cue(e,i);check(e,31,wav);e->set(e,151,.5f+.03f*i);e->set(e,84,1);cue(e,i);
  }
  void*buf=NULL;intptr_t bytes=e->dispatch(e,23,0,0,&buf,0);T(bytes>0);
  printf("Saved state v%d, %ld bytes\n",((vs_project_snapshot*)buf)->version,(long)bytes);
  FILE*f=fopen(j?"linked.bin":"plain.bin","wb");T(f&&fwrite(buf,bytes,1,f)==1);fclose(f);
 }
 }else{
 T(e->parameters==3403&&e->version>=2000);
 for(int j=0;j<=1;j++){
  FILE*f=fopen(j?"linked.bin":"plain.bin","rb");T(f);vs_project_snapshot buf={0};size_t n=fread(&buf,1,sizeof buf,f);fclose(f);
  T(n==buf.bytes);T(e->dispatch(e,24,0,n,&buf,0));
  if(j)check(e,354,"cue8.wav");
  for(int k=0;k<40;k++){pump(e);wait_ms(5);}
  T(fabs(e->get(e,10)-.225)<.001);T(fabs(e->get(e,7)-.87)<.001);
  for(int i=0;i<8;i++){
   char wav[24];snprintf(wav,sizeof wav,"cue%d.wav",i+1);
   note(e,24+i);check(e,31,j?wav:"1.wav");pos(e,j?.5f+.03f*i:.05f*(i+1));
  }
  T(e->get(e,566)==1.f && e->get(e,568)==0.f);
  printf("PASS direct restore v%d: all 8 cue positions, file assignments, pad mapping, BPM and fader. Follow = %f\n",buf.version,e->get(e,566));
 }
 unsigned char play[]={0xbf,109,126},stop[]={0xbf,109,1};
 cc(e,play);pump(e);T(tail_energy(e)>1);cc(e,stop);pump(e);T(tail_energy(e)<.01);puts("PASS MIDI PLAY/STOP, audible output and silence");
 }
 e->dispatch(e,1,0,0,NULL,0);dlclose(lib);
}
