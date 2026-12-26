/* Test host acknowledgments for control reset, modeled after Scratchivision.
 * Uses the native Linux bridge with no physical MPC attached. */
#define _POSIX_C_SOURCE 200809L
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <dlfcn.h>
typedef struct AEffect AEffect;
typedef intptr_t(*Master)(AEffect*,int32_t,int32_t,intptr_t,void*,float);
struct AEffect {
 int32_t magic;intptr_t(*dispatcher)(AEffect*,int32_t,int32_t,intptr_t,void*,float);
 void(*process)(AEffect*,float**,float**,int32_t);
 void(*setParameter)(AEffect*,int32_t,float);float(*getParameter)(AEffect*,int32_t);
 int32_t numPrograms,numParams,numInputs,numOutputs,flags;
 intptr_t resvd1,resvd2;int32_t initialDelay,realQualities,offQualities;
 float ioRatio;void *object,*user;int32_t uniqueID,version;
 void(*processReplacing)(AEffect*,float**,float**,int32_t);
 void(*processDoubleReplacing)(AEffect*,double**,double**,int32_t);char future[56];
};
static int edits,open_edit;
static int ack[140], motor_ack, redraw;
static float motor_value;
static intptr_t host(AEffect*fx,int32_t op,int32_t index,intptr_t v,void*p,float value){
 (void)v;(void)p;
 if(index==2&&op==43)open_edit++;
 if(index==2&&op==0&&open_edit==1){edits++;fx->setParameter(fx,2,value);}
 if(index==2&&op==44)open_edit--;
 if(op==0 && index>=0 && index<140){ack[index]++;if(index==2){motor_ack++;motor_value=value;}}
 if(op==42)redraw++;
 /* Behave like a host echo: a changed parameter may be written back. */
 if(op==0 && index==36)fx->setParameter(fx,index,value);
 return 1;
}
#define CHECK(cond) do{if(!(cond)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#cond);return 2;}}while(0)
int main(int argc,char**argv){
 CHECK(argc==2);
 void *lib=dlopen(argv[1],RTLD_NOW);if(!lib){fprintf(stderr,"%s\n",dlerror());return 2;}
 AEffect*(*create)(Master)=dlsym(lib,"VSTPluginMain");CHECK(create);
 AEffect *fx=create(host);CHECK(fx&&fx->numParams==3403);
 float ll[128],rr[128],*out[]={ll,rr};
 /* One press -> action once and one host-visible reset; no audio required. */
 fx->setParameter(fx,38,1.f);
 CHECK(fx->getParameter(fx,38)==0.f);
 fx->processReplacing(fx,NULL,out,128);
 CHECK(ack[38]==1);
 fx->processReplacing(fx,NULL,out,128);CHECK(ack[38]==1);
 /* Test STOP -> updated motor state + host receipt. */
 fx->setParameter(fx,37,1.f);
 fx->processReplacing(fx,NULL,out,128);
 CHECK(ack[37]==1);CHECK(motor_ack==1 && motor_value==0.f);
 CHECK(fx->getParameter(fx,2)<.01f);
 fx->setParameter(fx,36,1.f);
 fx->processReplacing(fx,NULL,out,128);
 CHECK(edits==2&&open_edit==0);CHECK(ack[36]==1);CHECK(motor_ack==2 && motor_value==1.f);
 CHECK(fx->getParameter(fx,2)>.99f);
 /* Continuous scratching must not cause host reset/UpdateDisplay storm. */
 int last=redraw;
 for(int i=0;i<100;i++){fx->setParameter(fx,6,(float)i/99.f);fx->processReplacing(fx,NULL,out,128);}
 CHECK(redraw-last<=2);
 fx->dispatcher(fx,1,0,0,NULL,0);dlclose(lib);
 puts("PASS: momentary buttons notify host; motor state follows PLAY/STOP; scratch controls avoid redraw storms.");
 return 0;
}
