#define main unused_ui_main
#include "test_vst2_ui_notifications.c"
#undef main
#include "overview.h"
#include <assert.h>
#include <string.h>
static atomic_int cursor,wave,worker;
static int yields;
static void pause_count(void){yields++;}
static intptr_t meter(AEffect*e,int32_t op,int32_t i,intptr_t v,void*p,float x){
 if(op==42&&!inside_process)atomic_fetch_add(&worker,1);
 if(op==0&&i==493)atomic_fetch_add(&cursor,1);
 if(op==0&&i>=573&&i<861)atomic_fetch_add(&wave,1);
 return host(e,op,i,v,p,x);
}
int main(int argc,char **argv){
 assert(argc==2);
 const int n=88200*7+37;
 float *pcm=malloc(sizeof(float)*n*2),a[288],b[288];assert(pcm);
 for(int i=0;i<n*2;i++)pcm[i]=(float)((i*137)%32749-16400)/18321;
 overview_scan(pcm,n,a,pause_count);overview_analyze(pcm,n,b);
 assert(yields==7&&!memcmp(a,b,sizeof a));free(pcm);
 void*lib=dlopen(argv[1],RTLD_NOW);assert(lib);
 AEffect*(*mk)(Master)=dlsym(lib,"VSTPluginMain");assert(mk);
 AEffect*e=mk(meter);assert(e);
 e->dispatcher(e,0,0,0,NULL,0);
 e->setParameter(e,36,1);
 for(int i=0;i<150;i++){
  if(i==30){cursor=0;wave=0;worker=0;phase_updates=0;}
  pump(e,441);
  struct timespec nap={0,10000000};nanosleep(&nap,NULL);
 }
 printf("Build %d: 52920 steady frames, cursor %d, waveform %d, platter %d, worker full refresh requests %d\n",e->version,cursor,wave,phase_updates,worker);
 assert(cursor>0&&phase_updates>0&&wave==0&&!wrong_thread);
 e->dispatcher(e,1,0,0,NULL,0);dlclose(lib);
}
