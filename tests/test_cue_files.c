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
 T(argc==2);void*lib=dlopen(argv[1],RTLD_NOW);T(lib);
 Effect*(*factory)(Master)=dlsym(lib,"VSTPluginMain");T(factory);
 Effect*e=factory(host);T(e);check(e,18,"1.wav");
 void *plain=NULL;
 T(e->dispatch(e,23,0,0,&plain,0)==offsetof(vs_project_snapshot,cue_paths));
 T(((vs_project_snapshot*)plain)->version==9);
 tap(e,248);note(e,24);
 for(int i=0;i<8;i++){e->set(e,151,.05f*(i+1));e->set(e,84,1);cue(e,i);}
 for(int i=0;i<8;i++){
    char file[24];snprintf(file,sizeof file,"cue%d.wav",i+1);
    e->set(e,149,(i+2)/255.f);check(e,17,file);tap(e,331+i);
    e->set(e,149,0);check(e,347+i,file);cue(e,i);check(e,31,file);pos(e,0);
    e->set(e,151,.5f+.03f*i);e->set(e,84,1);cue(e,i);
    if(i<7){cue(e,i+1);check(e,31,"1.wav");pos(e,.05f*(i+2));}
 }
 T(e->get(e,0)==0);
 e->set(e,149,10.f/255);check(e,17,"zzbad.wav");tap(e,331);
 check(e,16,"Could not decode");check(e,347,"cue1.wav");
 cue(e,0);tap(e,289);
 { float l[256],r[256],*o[]={l,r};double energy=0;
   for(int k=0;k<20;k++){e->render(e,NULL,o,256);for(int j=0;j<256;j++)energy+=fabs(l[j]);}
   T(energy>1.0);
 }
 tap(e,74);
 tap(e,355);check(e,356,"ORIGINAL");
 for(int i=0;i<8;i++){note(e,24+i);check(e,31,"1.wav");pos(e,.05f*(i+1));}
 void*data=NULL;intptr_t len=e->dispatch(e,23,0,0,&data,0);T(len==sizeof(vs_project_snapshot));
 Effect*r=factory(host);T(r->dispatch(r,24,0,len,data,0));check(r,354,"cue8.wav");check(r,356,"ORIGINAL");
 tap(r,355);
 for(int i=0;i<8;i++){
    char file[24];snprintf(file,sizeof file,"cue%d.wav",i+1);
    note(r,24+i);check(r,31,file);pos(r,.5f+.03f*i);
    cue(r,(i+1)%8);uint8_t m[]={191,i<4?114+i:90+i-4,127};cc(r,m);pump(r);
    check(r,31,file);pos(r,.5f+.03f*i);
    tap(r,339+i);check(r,347+i,"Original");check(r,31,"1.wav");pos(r,.05f*(i+1));
 }
 vs_project_snapshot *c=data;
 c->version=9;c->bytes=offsetof(vs_project_snapshot,cue_paths);c->checksum=2166136261u;
 for(size_t i=offsetof(vs_project_snapshot,bank);i<c->bytes;i++)c->checksum=(c->checksum^((uint8_t*)c)[i])*16777619u;
 T(r->dispatch(r,24,0,c->bytes,c,0));wait_ms(100);pump(r);cue(r,7);pos(r,.4f);
 e->dispatch(e,1,0,0,NULL,0);r->dispatch(r,1,0,0,NULL,0);
 puts("PASS 8 distinct cue files, touchscreen, pads, CC replay, original and independent marks, bypass, clear, project recall and v9 import");
 Effect*m=factory(host);T(m);check(m,18,"1.wav");tap(m,248);note(m,24);
 for(int i=0;i<2;i++){m->set(m,151,.1f*(1+i));m->set(m,84,1);cue(m,i);}
 m->set(m,149,2.f/255);check(m,17,"cue1.wav");tap(m,28);check(m,31,"cue1.wav");
 for(int i=2;i<4;i++){m->set(m,151,.1f*(1+i));m->set(m,84,1);note(m,24+i);}
 m->set(m,149,3.f/255);check(m,17,"cue2.wav");tap(m,28);check(m,31,"cue2.wav");
 for(int i=0;i<4;i++){cue(m,i);check(m,31,i<2?"1.wav":"cue1.wav");pos(m,.1f*(1+i));}
 cue(m,0);m->set(m,151,.5f);m->set(m,84,1);cue(m,4);
 cue(m,3);m->set(m,151,.6f);m->set(m,84,1);cue(m,5);
 cue(m,4);m->set(m,151,.7f);m->set(m,84,1);note(m,30);
 cue(m,5);m->set(m,151,.8f);m->set(m,84,1);cue(m,7);
 cue(m,1);m->set(m,151,.9f);m->set(m,84,1);cue(m,3);
 void *mix=NULL;intptr_t sz=m->dispatch(m,23,0,0,&mix,0);T(sz==sizeof(vs_project_snapshot));
 Effect*q=factory(host);T(q);T(q->dispatch(q,24,0,sz,mix,0));check(q,354,"cue1.wav");
 for(int i=0;i<8;i++){
    const char *name=(i==2||i==5||i==7)?"cue1.wav":"1.wav";
    float at=i==3?.9f:.1f*(i+1);
    cue(m,i);check(m,31,name);pos(m,at);
    note(q,24+i);check(q,31,name);pos(q,at);
 }
 for(int i=0;i<8;i++){tap(m,339+i);check(m,347+i,"Original");}
 m->dispatch(m,1,0,0,NULL,0);q->dispatch(q,1,0,0,NULL,0);
 dlclose(lib);
 puts("PASS mixed eight cues, Load to Platter twice, ARM from linked audio, overwrite one pad, project reload, clear shared audio");
 return 0;
}
