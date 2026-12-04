#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <dlfcn.h>
#include "../native/vs_project_state.h"
typedef struct AEffect AEffect;
typedef intptr_t(*Master)(AEffect*,int32_t,int32_t,intptr_t,void*,float);
struct AEffect{int32_t magic;intptr_t(*dispatcher)(AEffect*,int32_t,int32_t,intptr_t,void*,float);void(*process)(AEffect*,float**,float**,int32_t);void(*setParameter)(AEffect*,int32_t,float);float(*getParameter)(AEffect*,int32_t);int32_t numPrograms,numParams,numInputs,numOutputs,flags;intptr_t resvd1,resvd2;int32_t initialDelay,realQualities,realQualities2;float ioRatio;void*object,*user;int32_t uniqueID,version;void(*processReplacing)(AEffect*,float**,float**,int32_t);void(*processDoubleReplacing)(AEffect*,double**,double**,int32_t);char future[56];};
typedef struct{int32_t type,byteSize,deltaFrames,flags,noteLength,noteOffset;uint8_t midiData[4];char rest[4];}Midi;
typedef struct{int32_t n;intptr_t reserved;const void* events[2];}Events;
static intptr_t host(AEffect*a,int32_t op,int32_t i,intptr_t v,void*p,float f){(void)a;(void)op;(void)i;(void)v;(void)p;(void)f;return 1;}
#define T(c) do{if(!(c)){fprintf(stderr,"VST CUT LEARN FAIL L%d: %s\n",__LINE__,#c);return 2;}}while(0)
static void send(AEffect*a,int st,int note,int vel){Midi m={.type=1,.byteSize=sizeof(Midi),.midiData={(uint8_t)st,(uint8_t)note,(uint8_t)vel,0}};Events e={.n=1,.events={&m,NULL}};a->dispatcher(a,25,0,0,&e,0);float l[128],r[128],*o[2]={l,r};a->processReplacing(a,NULL,o,128);}
static int display(AEffect*a,int idx,const char*expected){char b[128]={0};a->dispatcher(a,7,idx,0,b,0);return strcmp(b,expected)==0;}
static uint32_t check(const vs_project_snapshot*c){const uint8_t*p=(const uint8_t*)c;uint32_t x=2166136261u;for(size_t i=offsetof(vs_project_snapshot,bank);i<sizeof(*c);i++){x^=p[i];x*=16777619u;}return x;}
int main(int argc,char**argv){T(argc==2);void*h=dlopen(argv[1],RTLD_NOW);T(h);AEffect*(*factory)(Master)=dlsym(h,"VSTPluginMain");T(factory);
 AEffect*a=factory(host);T(a && a->numParams==169);a->dispatcher(a,0,0,0,NULL,0);
 a->setParameter(a,140,1.f);T(display(a,143,"WAITING FOR A14 NOTE ON"));
 send(a,0x90,83,100);T(display(a,143,"CUT LEARNED: NOTE 83"));T(a->getParameter(a,139)<.1f);
 send(a,0x90,83,100);T(a->getParameter(a,139)>.9f);
 send(a,0x90,83,0);T(a->getParameter(a,139)<.1f);
 void*ptr=NULL;intptr_t n=a->dispatcher(a,23,0,0,&ptr,0);T(n==(intptr_t)sizeof(vs_project_snapshot));
 void*buf=malloc((size_t)n);T(buf);memcpy(buf,ptr,(size_t)n);
 AEffect*b=factory(host);T(b);b->dispatcher(b,0,0,0,NULL,0);
 T(b->dispatcher(b,24,0,n,buf,0)==1);
 T(display(b,143,"CUT LEARNED: NOTE 83"));
 send(b,0x90,83,127);T(b->getParameter(b,139)>.9f);send(b,0x80,83,0);T(b->getParameter(b,139)<.1f);
 /* v0.3.4 project chunk version 4 remains acceptable and uses default A14. */
 vs_project_snapshot*old=buf;old->version=4;memset(old->reserved_midi,0,sizeof old->reserved_midi);old->checksum=check(old);
 T(b->dispatcher(b,24,0,n,old,0)==1);
 T(display(b,143,"CUT FOLLOWS A14: 47"));
 T(b->getParameter(b,139)<.1f);
 free(buf);b->dispatcher(b,1,0,0,NULL,0);a->dispatcher(a,1,0,0,NULL,0);dlclose(h);
 puts("PASS VST2 CUT learn/monitor: new MIDI notes, release, persistent mapping, legacy v4 chunk compatibility");return 0;
}
