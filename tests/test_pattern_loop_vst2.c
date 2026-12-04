#define _POSIX_C_SOURCE 200809L
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <dlfcn.h>
#include <time.h>
typedef struct AEffect AEffect;
typedef intptr_t (*Master)(AEffect*,int32_t,int32_t,intptr_t,void*,float);
struct AEffect {
 int32_t magic;intptr_t (*dispatcher)(AEffect*,int32_t,int32_t,intptr_t,void*,float);
 void (*process)(AEffect*,float**,float**,int32_t);
 void (*setParameter)(AEffect*,int32_t,float);
 float (*getParameter)(AEffect*,int32_t);
 int32_t numPrograms,numParams,numInputs,numOutputs,flags;
 intptr_t resvd1,resvd2;int32_t initialDelay,realQualities,offQualities;
 float ioRatio;void *object,*user;int32_t uniqueID,version;
 void (*processReplacing)(AEffect*,float**,float**,int32_t);
 void (*processDoubleReplacing)(AEffect*,double**,double**,int32_t);char future[56];
};

static intptr_t host(AEffect*fx,int32_t op,int32_t ix,intptr_t v,void*p,float f){
 (void)fx;(void)ix;(void)v;(void)p;(void)f;
 (void)op;
 return 1;
}
#define OK(x) do{if(!(x)){fprintf(stderr,"FAIL %s line %d\n",#x,__LINE__);return 2;}}while(0)
static void process(AEffect *fx,int frames){
 float left[128],right[128],*out[]={left,right};
 while(frames>0){int n=frames<128?frames:128;fx->processReplacing(fx,NULL,out,n);frames-=n;}
}
int main(int argc,char**argv){
 OK(argc==2);
 void*lib=dlopen(argv[1],RTLD_NOW);if(!lib){fprintf(stderr,"%s\n",dlerror());return 2;}
 AEffect*(*open_plugin)(Master)=dlsym(lib,"VSTPluginMain");OK(open_plugin);
 AEffect *fx=open_plugin(host);OK(fx && fx->numParams==169);
 fx->dispatcher(fx,0,0,0,NULL,0);
 fx->setParameter(fx,10,1.0f); /* 240 BPM, ~11,025 sample frames */
 fx->setParameter(fx,75,1.f); /* Baby touchscreen */
 process(fx,5500);
 OK(fx->getParameter(fx,97)>.02f);
 fx->setParameter(fx,75,1.f); /* rapid same-pad retrigger */
 process(fx,7500); /* would have stopped by now without a restart */
 OK(fx->getParameter(fx,97)>.02f);
 process(fx,4000);
 OK(fx->getParameter(fx,97)<.01f);
 fx->setParameter(fx,108,1.0f); /* legacy Boomerang input still works */
 process(fx,11025*4);
 OK(fx->getParameter(fx,108)>.5f); /* held, but not running */
 OK(fx->getParameter(fx,97)<.01f);
 fx->setParameter(fx,108,0.f);
 fx->setParameter(fx,108,1.f);
 process(fx,130);
 fx->setParameter(fx,108,0.f);
 process(fx,1000);
 OK(fx->getParameter(fx,97)>.5f); /* lift doesn't truncate a one-shot */
 process(fx,12000);
 OK(fx->getParameter(fx,97)<.01f);
 fx->dispatcher(fx,1,0,0,NULL,0);
 dlclose(lib);
 puts("PASS: VST2 touchscreen retriggers rapidly; neither legacy hold nor release loops or cuts a one-shot");
 return 0;
}
