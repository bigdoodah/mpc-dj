#define _POSIX_C_SOURCE 200809L
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <dlfcn.h>
#include <time.h>
#include <math.h>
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
static int echoes;
static intptr_t host(AEffect*fx,int32_t op,int32_t ix,intptr_t v,void*p,float f){
 (void)v;(void)p;
 if(op==0&&(ix==1||ix==97)){
  echoes++;
  fx->setParameter(fx,ix,f); /* real MPC may echo display automation */
 }
 return 1;
}
#define OK(x) do{if(!(x)){fprintf(stderr,"FAIL %s at %d\n",#x,__LINE__);return 2;}}while(0)
static void audio(AEffect *fx,int frames){
 float left[128],right[128],*out[]={left,right};
 while(frames>0){int n=frames<128?frames:128;fx->processReplacing(fx,NULL,out,n);frames-=n;}
}
static void rest_ms(int ms){struct timespec t={ms/1000,(long)(ms%1000)*1000000L};nanosleep(&t,NULL);}
int main(int argc,char**argv){
 OK(argc==2);
 void*l=dlopen(argv[1],RTLD_NOW);if(!l){fprintf(stderr,"%s\n",dlerror());return 2;}
 AEffect*(*plugin)(Master)=dlsym(l,"VSTPluginMain");OK(plugin);
 AEffect*fx=plugin(host);OK(fx && fx->numParams==182);
 fx->dispatcher(fx,0,0,0,NULL,0);
 fx->setParameter(fx,10,1.0f); /* tempo 240 bpm */
 fx->setParameter(fx,75,1.f); /* direct momentary BABY button */
 audio(fx,6000);
 rest_ms(60); /* force host echo while one-shot is active */
 OK(echoes>0);
 audio(fx,5800);
 OK(fx->getParameter(fx,97)<.01f); /* echo must not restart it */
 fx->setParameter(fx,75,1.f);
 audio(fx,100);
 OK(fx->getParameter(fx,97)>.02f);
 fx->setParameter(fx,111,1.f); /* STAB interrupts with one new scratch */
 audio(fx,1100);
 rest_ms(60);
 OK(fx->getParameter(fx,97)>.55f);
 audio(fx,10600);
 OK(fx->getParameter(fx,97)<.01f);
 fx->dispatcher(fx,1,0,0,NULL,0);dlclose(l);
 puts("PASS: one-shot retriggers but host automation echoes never restart it");
 return 0;
}
