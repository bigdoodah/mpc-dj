#define _POSIX_C_SOURCE 200809L
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dlfcn.h>
#include "../native/vs_project_state.h"
typedef struct AEffect AEffect;
typedef intptr_t(*Master)(AEffect*,int32_t,int32_t,intptr_t,void*,float);
struct AEffect{int32_t magic;intptr_t(*dispatcher)(AEffect*,int32_t,int32_t,intptr_t,void*,float);void(*process)(AEffect*,float**,float**,int32_t);void(*setParameter)(AEffect*,int32_t,float);float(*getParameter)(AEffect*,int32_t);int32_t numPrograms,numParams,numInputs,numOutputs,flags;intptr_t resvd1,resvd2;int32_t initialDelay,realQualities,realQualities2;float ioRatio;void*object,*user;int32_t uniqueID,version;void(*processReplacing)(AEffect*,float**,float**,int32_t);void(*processDoubleReplacing)(AEffect*,double**,double**,int32_t);char future[56];};
typedef struct {int32_t type,byteSize,deltaFrames,flags,noteLength,noteOffset;unsigned char midiData[4];char reserved[4];} Midi;
typedef struct {int32_t numEvents;intptr_t reserved;const void*events[2];} Events;
static intptr_t host(AEffect*a,int32_t op,int32_t i,intptr_t v,void*p,float f){(void)a;(void)op;(void)i;(void)v;(void)p;(void)f;return 1;}
#define T(x) do{if(!(x)){fprintf(stderr,"VST MIDI LEARN FAIL %d: %s\n",__LINE__,#x);return 2;}}while(0)
static void send(AEffect*e,int status,int note,int vel){
 Midi m={.type=1,.byteSize=sizeof(Midi),.midiData={(unsigned char)status,(unsigned char)note,(unsigned char)vel,0}};
 Events b={.numEvents=1,.reserved=0,.events={&m,0}};
 e->dispatcher(e,25,0,0,&b,0);
 float l[128],r[128],*out[2]={l,r};e->processReplacing(e,NULL,out,128);
}
int main(int argc,char**argv){
 T(argc==2);void*h=dlopen(argv[1],RTLD_NOW);if(!h){fprintf(stderr,"dlopen: %s\n",dlerror());return 2;}
 AEffect*(*make)(Master)=dlsym(h,"VSTPluginMain");T(make);
 AEffect*a=make(host);T(a&&a->numParams==169);a->dispatcher(a,0,0,0,NULL,0);
 a->setParameter(a,119,1.f);int notes[16]={60,62,64,65,67,69,71,72,74,76,77,79,81,83,84,86};
 for(int i=0;i<16;i++){send(a,0x90,notes[i],110);send(a,0x80,notes[i],0);}
 char b[64]={0};a->dispatcher(a,7,122,0,b,0);T(strcmp(b,"BANK A: LEARNED (16)")==0);
 send(a,0x90,24,110);T(a->getParameter(a,97)<.005f);
 send(a,0x90,60,110);T(a->getParameter(a,97)>.07f&&a->getParameter(a,97)<.08f);
 send(a,0x80,60,0);T(a->getParameter(a,97)>.07f);
 void*buf=NULL;intptr_t len=a->dispatcher(a,23,0,0,&buf,0);T(len==(intptr_t)sizeof(vs_project_snapshot) && buf);
 void*save=malloc((size_t)len);T(save);memcpy(save,buf,(size_t)len);
 AEffect*c=make(host);T(c);c->dispatcher(c,0,0,0,NULL,0);
 T(c->dispatcher(c,24,0,len,save,0)==1);
 send(c,0x90,60,110);T(c->getParameter(c,97)>.07f&&c->getParameter(c,97)<.08f);
 send(c,0x80,60,0);T(c->getParameter(c,97)>.07f);
 c->setParameter(c,121,1.f);c->dispatcher(c,7,122,0,b,0);T(strcmp(b,"BANK A: C0 MAJOR")==0);
 send(c,0x90,24,110);T(c->getParameter(c,97)>.07f&&c->getParameter(c,97)<.08f);
 send(c,0x80,24,0);
 free(save);c->dispatcher(c,1,0,0,NULL,0);a->dispatcher(a,1,0,0,NULL,0);dlclose(h);
 puts("PASS VST2 MIDI Learn: UI learn button, 16 Notes-mode MIDI events, host project state, reset, and physical one-shots");return 0;
}
