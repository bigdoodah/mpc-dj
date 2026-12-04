/* Standalone VST2 bridge smoke test: loads the Linux native bridge into a fake host. */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <dlfcn.h>
typedef struct AEffect AEffect;
typedef intptr_t (*Master)(AEffect*,int32_t,int32_t,intptr_t,void*,float);
struct AEffect {
 int32_t magic;
 intptr_t(*dispatcher)(AEffect*,int32_t,int32_t,intptr_t,void*,float);
 void(*process)(AEffect*,float**,float**,int32_t);
 void(*setParameter)(AEffect*,int32_t,float);
 float(*getParameter)(AEffect*,int32_t);
 int32_t numPrograms,numParams,numInputs,numOutputs,flags;
 intptr_t resvd1,resvd2;
 int32_t initialDelay,realQualities,offQualities;
 float ioRatio;void*object,*user;int32_t uniqueID,version;
 void(*processReplacing)(AEffect*,float**,float**,int32_t);
 void(*processDoubleReplacing)(AEffect*,double**,double**,int32_t);
 char future[56];
};
static intptr_t master(AEffect*fx,int32_t op,int32_t i,intptr_t v,void*p,float f){(void)fx;(void)op;(void)i;(void)v;(void)p;(void)f;return 1;}
#define MUST(x) do{if(!(x)){fprintf(stderr,"FAILED at %d: %s\n",__LINE__,#x);return 2;}}while(0)
int main(int argc,char**argv){
 MUST(argc==2);
 void*lib=dlopen(argv[1],RTLD_NOW);if(!lib){fprintf(stderr,"dlopen %s\n",dlerror());return 2;}
 AEffect*(*make)(Master)=dlsym(lib,"VSTPluginMain");MUST(make);
 AEffect*fx=make(master);MUST(fx);MUST(fx->magic==0x56737450 && fx->numParams==40 && fx->numInputs==0 && fx->numOutputs==2);
 char b[256]={0};MUST(fx->dispatcher(fx,45,0,0,b,0));MUST(!strcmp(b,"Vinyl Scratch G2"));
 fx->dispatcher(fx,10,0,0,NULL,44100);
 fx->dispatcher(fx,11,0,256,NULL,0);
 fx->setParameter(fx,7,1.f);MUST(fx->getParameter(fx,7)>.9f);
 const int count=256;float l[count],r[count];float*o[2]={l,r};int positive=0;
 for(int k=0;k<120;k++){
   fx->processReplacing(fx,NULL,o,count);
   for(int j=0;j<count;j++){MUST(isfinite(l[j])&&isfinite(r[j]));if(fabsf(l[j])+fabsf(r[j])>0.001f)positive++;}
 }
 MUST(positive>100);
 fx->setParameter(fx,7,0.f);
 for(int k=0;k<20;k++)fx->processReplacing(fx,NULL,o,count);
 double cut=0;
 for(int k=0;k<count;k++)cut+=fabsf(l[k])+fabsf(r[k]);
 MUST(cut<.01);
 fx->setParameter(fx,1,2.f/7.f); /* Forward pattern */
 fx->setParameter(fx,7,1.f);
 for(int k=0;k<20;k++)fx->processReplacing(fx,NULL,o,count);
 MUST(fx->getParameter(fx,1)>0.25f);
 /* Verify user-initiated record-slot switch and browser source choice don't crash. */
 fx->setParameter(fx,0,1.f/7.f);
 fx->setParameter(fx,13,0.f);
 for(int k=0;k<12;k++)fx->processReplacing(fx,NULL,o,count);
 fx->dispatcher(fx,1,0,0,NULL,0);
 dlclose(lib);
 puts("PASS: native VST2 bridge loads, identifies as Gen2 instrument, renders, scratches, cuts, and closes.");return 0;
}
