#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <time.h>
#include <math.h>
#include <dlfcn.h>
typedef struct AEffect AEffect;
typedef intptr_t(*Master)(AEffect*,int32_t,int32_t,intptr_t,void*,float);
struct AEffect {
 int32_t magic;intptr_t(*dispatcher)(AEffect*,int32_t,int32_t,intptr_t,void*,float);
 void(*process)(AEffect*,float**,float**,int32_t);
 void(*setParameter)(AEffect*,int32_t,float);float(*getParameter)(AEffect*,int32_t);
 int32_t numPrograms,numParams,numInputs,numOutputs,flags;
 intptr_t resvd1,resvd2;int32_t initialDelay,realQualities,realQualities2;
 float ioRatio;void*object,*user;int32_t uniqueID,version;
 void(*processReplacing)(AEffect*,float**,float**,int32_t);
 void(*processDoubleReplacing)(AEffect*,double**,double**,int32_t);char future[56];
};
/* This fixture needs the same 64-bit VST2 struct layout used by bridge. */
static int pattern_updates, redraws, pattern_resets;
static intptr_t host(AEffect*fx,int32_t op,int32_t ix,intptr_t v,void*p,float x){
 (void)fx;(void)v;(void)p;(void)x;
 if(op==0){if(ix==1)pattern_updates++;if(ix>=74&&ix<=81)pattern_resets++;}
 if(op==42)redraws++;
 return 1;
}
#define OK(x) do{if(!(x)){fprintf(stderr,"FAIL %s line %d\n",#x,__LINE__);return 2;}}while(0)
static void audio(AEffect *fx){float l[128],r[128],*out[]={l,r};fx->processReplacing(fx,NULL,out,128);}
int main(int argc,char**argv){
 OK(argc==2);void*lib=dlopen(argv[1],RTLD_NOW);if(!lib){fprintf(stderr,"%s\n",dlerror());return 2;}
 AEffect*(*create)(Master)=dlsym(lib,"VSTPluginMain");OK(create);
 AEffect *fx=create(host);OK(fx&&fx->numParams==182);
 /* Each distinct momentary press resets and notifies the host. */
 fx->setParameter(fx,75,1.f);audio(fx);
 OK(fabsf(fx->getParameter(fx,1)-1.f/7.f)<.02f);
 OK(fx->getParameter(fx,75)<.01f && pattern_resets>=1 && pattern_updates==1);
 fx->setParameter(fx,75,1.f);audio(fx);
 OK(fabsf(fx->getParameter(fx,1)-1.f/7.f)<.02f && pattern_updates==2);
 fx->setParameter(fx,74,1.f);audio(fx);OK(fx->getParameter(fx,1)<.01f);
 fx->setParameter(fx,78,1.f);audio(fx); /* Transform */
 OK(fabsf(fx->getParameter(fx,1)-4.f/7.f)<.02f);
 /* Fader is an absolute parameter: XYPad writes the X touch fraction;
  * verify multiple jumps rather than requiring slider pickup. */
 for(int i=0;i<50;i++){
   float x=(float)((i*31)%51)/50.f;
   fx->setParameter(fx,7,x);audio(fx);
   OK(fabsf(fx->getParameter(fx,7)-x)<.011f);
 }
 OK(redraws<=2); /* No repeated whole-screen updates from fader. */
 fx->setParameter(fx,11,1.f);audio(fx); /* Cue */
 OK(fx->getParameter(fx,11)<.01f);
 fx->dispatcher(fx,1,0,0,NULL,0);dlclose(lib);
 puts("PASS: momentary one-shot retrigger + Manual + host updates, absolute fader, CUE and no redraw storm");
 return 0;
}
