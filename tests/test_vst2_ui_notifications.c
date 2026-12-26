/* Mock host checks audio-timed platter publishes and worker waveform bins. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <stddef.h>
#include <stdatomic.h>
#include <dlfcn.h>
#include <time.h>
#include <math.h>
typedef struct AEffect AEffect;
typedef intptr_t (*Master)(AEffect*,int32_t,int32_t,intptr_t,void*,float);
struct AEffect {
 int32_t magic;intptr_t (*dispatcher)(AEffect*,int32_t,int32_t,intptr_t,void*,float);
 void (*process)(AEffect*,float**,float**,int32_t);
 void (*setParameter)(AEffect*,int32_t,float);float(*getParameter)(AEffect*,int32_t);
 int32_t numPrograms,numParams,numInputs,numOutputs,flags;
 intptr_t resvd1,resvd2;int32_t initialDelay,realQualities,offQualities;
 float ioRatio;void *object,*user;int32_t uniqueID,version;
 void (*processReplacing)(AEffect*,float**,float**,int32_t);
 void (*processDoubleReplacing)(AEffect*,double**,double**,int32_t);char future[56];
};
static atomic_int phase_updates, bars_updates, display_updates;
static _Atomic float latest_phase;
static atomic_int wrong_thread;
static _Thread_local int inside_process;
static intptr_t host(AEffect *e,int32_t op,int32_t index,intptr_t v,void *p,float x){
 (void)e;(void)v;(void)p;(void)x;
 if(op==0&&index==46){
    if(!inside_process)atomic_fetch_add(&wrong_thread,1);
    atomic_store(&latest_phase,x);atomic_fetch_add(&phase_updates,1);
 }
 if(op==0&&index>=50&&index<74)atomic_fetch_add(&bars_updates,1);
 if(op==42)atomic_fetch_add(&display_updates,1);
 return 1;
}
static void pump(AEffect *fx,int n){float left[128],right[128],*out[]={left,right};
 inside_process=1;
 while(n>0){int part=n>128?128:n;fx->processReplacing(fx,NULL,out,part);n-=part;}
 inside_process=0;
}
static void touch(AEffect *fx,double a){
 fx->setParameter(fx,48,.5f+.4f*(float)cos(a));
 fx->setParameter(fx,49,.5f+.4f*(float)sin(a));
 pump(fx,128);
}
static int tracks(AEffect *fx,float phase,float head){
 const float shift=remainderf(fx->getParameter(fx,46)-phase,1.f);
 const float travel=(fx->getParameter(fx,151)-head)*(5.f/3.f);
 return fabsf(remainderf(shift-travel,1.f))<.023f;
}
int main(int argc,char**argv){
 if(argc!=2)return 3;
 void*lib=dlopen(argv[1],RTLD_NOW);
 if(!lib){fprintf(stderr,"dlopen %s\n",dlerror());return 2;}
 AEffect*(*open)(Master)=dlsym(lib,"VSTPluginMain");
 if(!open)return 2;
 AEffect*fx=open(host);if(!fx||fx->numParams!=3403)return 2;
 fx->dispatcher(fx,0,0,0,NULL,0); // effOpen starts display notification worker
 pump(fx,3200);
 struct timespec pause={0,230000000};nanosleep(&pause,NULL);
 int phase=atomic_load(&phase_updates), wave=atomic_load(&bars_updates), redraw=atomic_load(&display_updates);
 if(phase<1||wave!=24||redraw<1){
  fprintf(stderr,"FAIL UI notifications: phase=%d, bins=%d, update=%d\n",phase,wave,redraw);
  fx->dispatcher(fx,1,0,0,NULL,0);dlclose(lib);return 2;
 }
 fx->setParameter(fx,36,1.f);
 pump(fx,3300);
 if(atomic_load(&phase_updates)<=phase || !(atomic_load(&latest_phase)>0.f)){
  fprintf(stderr,"FAIL WAV PLAY does not publish motion within 75 ms\n");return 2;
 }
 if(!tracks(fx,0.f,0.f)){fprintf(stderr,"FAIL forward playback phase drift\n");return 2;}
 fx->setParameter(fx,37,1.f);pump(fx,44100);
 fx->setParameter(fx,151,.40f);pump(fx,1024);
 fx->setParameter(fx,5,1.f);
 touch(fx,-.1);
 float h=fx->getParameter(fx,151),p0=fx->getParameter(fx,46);
 touch(fx,.52);
 pump(fx,6500);
 float forward=atomic_load(&latest_phase);
 if(remainderf(forward-p0,1.f)<=.02f || fx->getParameter(fx,151)<=h || !tracks(fx,p0,h)){
  fprintf(stderr,"FAIL forward audio-motion publish\n");return 2;
 }
 h=fx->getParameter(fx,151);p0=fx->getParameter(fx,46);
 touch(fx,-.20);pump(fx,6500);
 if(remainderf(atomic_load(&latest_phase)-forward,1.f)>=-.02f || fx->getParameter(fx,151)>=h || !tracks(fx,p0,h)){
  fprintf(stderr,"FAIL backward audio-motion publish\n");return 2;
 }
 p0=fx->getParameter(fx,46);h=fx->getParameter(fx,151);
 fx->setParameter(fx,48,.5f);fx->setParameter(fx,49,.5f);
 fx->setParameter(fx,5,0.f);fx->setParameter(fx,36,1.f);
 pump(fx,6400);
 if(!tracks(fx,p0,h)){fprintf(stderr,"FAIL phase drift after touch release\n");return 2;}
 if(atomic_load(&wrong_thread)){fprintf(stderr,"FAIL off-callback platter notification\n");return 2;}
 fx->dispatcher(fx,1,0,0,NULL,0);dlclose(lib);
 printf("PASS: Hand-speed-driven and PCM-synced audio-callback platter updates, initial notifications=%d, waveform bins=%d, redraws=%d\n",phase,wave,redraw);
 return 0;
}
