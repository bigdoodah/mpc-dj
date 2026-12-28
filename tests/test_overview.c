#define main legacy_ui_main
#include "test_vst2_ui_notifications.c"
#undef main
#include "overview.h"
#include <assert.h>
static atomic_int updates;
static intptr_t watch(AEffect*e,int32_t op,int32_t i,intptr_t v,void*p,float x){
 if(op==0&&i>=573&&i<861){
  assert(!inside_process&&i<861&&e->getParameter(e,i)==x);
  atomic_fetch_add(&updates,1);
 }
 return host(e,op,i,v,p,x);
}
static void settle(void){struct timespec nap={0,250000000};nanosleep(&nap,NULL);}
int main(int argc,char**argv){
 assert(argc==2);
 float pcm[5760]={0},out[288];
 for(int i=0;i<288;i++)pcm[2*(10*i+7)+(i%2)]=i%2?-1.f:1.f;
 overview_analyze(pcm,2880,out);
 for(int i=0;i<288;i++)assert(lroundf(out[i]*255)==248);
 pcm[0]=pcm[1]=.5f;overview_analyze(pcm,1,out);
 for(int i=0;i<288;i++)assert(lroundf(out[i]*255)==135);
 overview_analyze(NULL,0,out);
 for(int i=0;i<288;i++)assert(out[i]==0);
 puts("PASS isolated impulses in both channels across every bin, single frame, empty input");
 void*lib=dlopen(argv[1],RTLD_NOW);assert(lib);
 AEffect*(*mk)(Master)=dlsym(lib,"VSTPluginMain");assert(mk);
 AEffect*fx=mk(watch);assert(fx&&fx->numParams==867&&fx->version==2034);
 fx->dispatcher(fx,0,0,0,NULL,0);settle();
 for(int j=0;j<288;j++){
  int i=j+573;out[j]=fx->getParameter(fx,i);assert(out[j]>0);
  fx->setParameter(fx,i,0);assert(fx->getParameter(fx,i)==out[j]);
  assert(!fx->dispatcher(fx,26,i,0,NULL,0));
 }
 int count=atomic_load(&updates);assert(count==288);
 fx->setParameter(fx,36,1);for(int i=0;i<50;i++){pump(fx,256);struct timespec dt={0,5000000};nanosleep(&dt,NULL);}
 assert(atomic_load(&updates)==count&&atomic_load(&phase_updates)>0);
 fx->setParameter(fx,0,1.f/7);settle();assert(atomic_load(&updates)>count);
 assert(fx->getParameter(fx,573)==0);
 fx->setParameter(fx,0,0);settle();
 for(int j=0;j<288;j++)assert(fx->getParameter(fx,573+j)==out[j]);
 fx->dispatcher(fx,1,0,0,NULL,0);dlclose(lib);
 puts("PASS 288 read-only display values; zero new column publications during playback; A/B/A exact recall");
}
