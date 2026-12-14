#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <dlfcn.h>
#include "../native/vs_project_state.h"
typedef struct AEffect AEffect;
typedef intptr_t(*Master)(AEffect*,int32_t,int32_t,intptr_t,void*,float);
struct AEffect{int32_t magic;intptr_t(*dispatcher)(AEffect*,int32_t,int32_t,intptr_t,void*,float);void(*process)(AEffect*,float**,float**,int32_t);void(*setParameter)(AEffect*,int32_t,float);float(*getParameter)(AEffect*,int32_t);int32_t numPrograms,numParams,numInputs,numOutputs,flags;intptr_t resvd1,resvd2;int32_t initialDelay,realQualities,realQualities2;float ioRatio;void*object,*user;int32_t uniqueID,version;void(*processReplacing)(AEffect*,float**,float**,int32_t);void(*processDoubleReplacing)(AEffect*,double**,double**,int32_t);char future[56];};
static intptr_t host(AEffect*a,int32_t op,int32_t i,intptr_t v,void*p,float f){(void)a;(void)op;(void)i;(void)v;(void)p;(void)f;return 1;}
int main(int argc,char**argv){if(argc!=2)return 2;void*lib=dlopen(argv[1],RTLD_NOW);if(!lib)return 2;
AEffect*(*make)(Master)=dlsym(lib,"VSTPluginMain");AEffect*f=make(host);if(!f)return 2;
vs_project_snapshot_v1 s={0};s.magic=VS_SNAPSHOT_MAGIC;s.version=1;s.bytes=sizeof s;s.bank=0;
s.controls[0]=.125f;s.controls[1]=0.f;s.controls[2]=1.f;s.controls[7]=.8f;
uint32_t x=2166136261u;const unsigned char*p=(const unsigned char*)&s;
for(size_t i=offsetof(vs_project_snapshot_v1,bank);i<sizeof s;i++){x^=p[i];x*=16777619u;}s.checksum=x;
if(f->dispatcher(f,24,0,sizeof s,&s,0)!=1){fprintf(stderr,"0.2.6 old chunk rejected\n");return 2;}
float v=f->getParameter(f,7);if(v<.79f||v>.81f){fprintf(stderr,"old fader not restored %f\n",v);return 2;}
/* Existing v0.3.1 snapshot, version 2: quality/cut-in weren't present.
 * They must keep their new defaults, not be overwritten by the unused slots. */
vs_project_snapshot_v3 oldv2={0};oldv2.magic=VS_SNAPSHOT_MAGIC;
oldv2.version=2;oldv2.bytes=sizeof oldv2;
oldv2.controls[7]=.4f;
x=2166136261u;p=(const unsigned char*)&oldv2;
for(size_t i=offsetof(vs_project_snapshot_v3,bank);i<sizeof oldv2;i++){x^=p[i];x*=16777619u;}
oldv2.checksum=x;
if(f->dispatcher(f,24,0,sizeof oldv2,&oldv2,0)!=1){fprintf(stderr,"v2 cue chunk rejected\n");return 2;}
if(f->getParameter(f,117)!=0.f){fprintf(stderr,"reserved parameter must stay inactive\n");return 2;}
float cut=f->getParameter(f,118);
if(cut<.15f||cut>.16f){fprintf(stderr,"v2 restore changed cut-in default: %f\n",cut);return 2;}
/* Exact previous v0.3.2 v3 chunk had cue points and 15 stored controls,
 * but no learned mapping. It must restore successfully into v4. */
vs_project_snapshot_v3 oldv3={0};
oldv3.magic=VS_SNAPSHOT_MAGIC;oldv3.version=3;oldv3.bytes=sizeof oldv3;
oldv3.controls[7]=.61f;oldv3.controls[13]=0.0f;oldv3.controls[14]=.50f;
x=2166136261u;p=(const unsigned char*)&oldv3;
for(size_t i=offsetof(vs_project_snapshot_v3,bank);i<sizeof oldv3;i++){x^=p[i];x*=16777619u;}
oldv3.checksum=x;
if(f->dispatcher(f,24,0,sizeof oldv3,&oldv3,0)!=1){fprintf(stderr,"v3 audio chunk rejected\n");return 2;}
v=f->getParameter(f,7);
if(v<.60f||v>.62f){fprintf(stderr,"v3 fader failed: %f\n",v);return 2;}
/* Save it again; the new v4 struct must be returned. */
void*outchunk=NULL;
if(f->dispatcher(f,23,0,0,&outchunk,0)!=(intptr_t)sizeof(vs_project_snapshot)){
 fprintf(stderr,"v3 to v4 saved chunk failed\n");return 2;
}
const vs_project_snapshot*newv4=(const vs_project_snapshot*)outchunk;
if(newv4->version!=VS_SNAPSHOT_VERSION || newv4->bank_a_custom){fprintf(stderr,"old project should retain default map\n");return 2;}
/* Recreate the exact pre-extension v5 bytes and checksum. */
vs_project_snapshot prev=*newv4;
prev.version=5;prev.bytes=offsetof(vs_project_snapshot,extra_cue_frames);
prev.cue_bits[0]=16;prev.cue_frames[0][4]=400;
x=2166136261u;p=(const unsigned char*)&prev;
for(size_t i=offsetof(vs_project_snapshot,bank);i<prev.bytes;i++){x^=p[i];x*=16777619u;}
prev.checksum=x;
if(f->dispatcher(f,24,0,prev.bytes,&prev,0)!=1)return 2;
if(f->dispatcher(f,23,0,0,&outchunk,0)!=(intptr_t)sizeof prev)return 2;
if(((vs_project_snapshot*)outchunk)->cue_frames[0][4]!=400)return 2;
prev.version=6;prev.bytes=offsetof(vs_project_snapshot,bank_b_note);
prev.cue_bits[0]|=256;prev.extra_cue_frames[0][3]=1234;
x=2166136261u;p=(const unsigned char*)&prev;
for(size_t i=offsetof(vs_project_snapshot,bank);i<prev.bytes;i++){x^=p[i];x*=16777619u;}
prev.checksum=x;
if(f->dispatcher(f,24,0,prev.bytes,&prev,0)!=1)return 2;
if(f->dispatcher(f,23,0,0,&outchunk,0)!=(intptr_t)sizeof prev)return 2;
if(((vs_project_snapshot*)outchunk)->extra_cue_frames[0][3]!=1234)return 2;
prev.version=7;prev.bytes=offsetof(vs_project_snapshot,extra);
prev.bank_b_custom=1;for(int i=0;i<16;i++)prev.bank_b_note[i]=100+i;
x=2166136261u;p=(const unsigned char*)&prev;
for(size_t i=offsetof(vs_project_snapshot,bank);i<prev.bytes;i++){x^=p[i];x*=16777619u;}
prev.checksum=x;
if(f->dispatcher(f,24,0,prev.bytes,&prev,0)!=1)return 2;
if(f->dispatcher(f,23,0,0,&outchunk,0)!=(intptr_t)sizeof prev)return 2;
if(((vs_project_snapshot*)outchunk)->bank_b_note[15]!=115||((vs_project_snapshot*)outchunk)->enabled[1])return 2;
f->dispatcher(f,1,0,0,NULL,0);dlclose(lib);
puts("PASS old v0.2.6 project chunk accepted, previous parameter values preserved");return 0;}
