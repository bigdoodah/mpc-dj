#define main ignored_ui
#include "test_vst2_ui_notifications.c"
#undef main
#include <assert.h>
#include <string.h>
static atomic_int mask,changes,drop;
static intptr_t show(AEffect*e,int32_t op,int32_t i,intptr_t v,void*p,float x){
 if(op==0&&i>=861&&i<867){
   assert(!inside_process);
   if(x>.5f && atomic_exchange(&drop,0))return 1;
   if(x>.5f)atomic_fetch_or(&mask,1<<(i-861));else atomic_fetch_and(&mask,~(1<<(i-861)));
   atomic_fetch_add(&changes,1);
   e->setParameter(e,i,1-x);assert(e->getParameter(e,i)==x);
 }
 return 1;
}
static void check(AEffect*e,int row,const char*name){
 for(int j=0;j<100;j++){
   struct timespec nap={0,10000000};nanosleep(&nap,NULL);
   pump(e,128);
   char text[128]={0};e->dispatcher(e,7,row+17,0,text,0);
   if(mask==(1<<(row-1)) && strstr(text,name)){
     for(int k=0;k<6;k++)assert(e->getParameter(e,861+k)==(k==row-1));
     return;
   }
 }
 fprintf(stderr,"expected %s on row %d mask %d\n",name,row,mask);abort();
}
int main(int argc,char **argv){
 assert(argc==2);void*l=dlopen(argv[1],RTLD_NOW);assert(l);
 AEffect*(*mk)(Master)=dlsym(l,"VSTPluginMain");assert(mk);
 AEffect*e=mk(show);assert(e&&e->version==2034);e->dispatcher(e,0,0,0,NULL,0);
 check(e,1,"01.wav");
 for(int i=1;i<=6;i++){
  e->setParameter(e,89+i,1);e->setParameter(e,89+i,0);
  char name[16];snprintf(name,16,"0%d.wav",i);check(e,i,name);
 }
 e->setParameter(e,27,1);check(e,1,"07.wav");
 e->setParameter(e,91,1);e->setParameter(e,91,0);check(e,2,"08.mp3");
 struct timespec settle={0,120000000};nanosleep(&settle,NULL);
 int before=changes;
 e->setParameter(e,95,1);
 struct timespec nap={0,150000000};nanosleep(&nap,NULL);
 check(e,2,"08.mp3");assert(changes==before);
 e->setParameter(e,26,1);check(e,1,"01.wav");
 nanosleep(&settle,NULL);
 drop=1;
 e->setParameter(e,92,1);e->setParameter(e,92,0);
 check(e,3,"03.wav");assert(drop==0);
 for(int round=0;round<8;round++){
   for(int i=0;i<6;i++){
     int row=(round+i)%6;
     e->setParameter(e,90+row,1);e->setParameter(e,90+row,0);
     pump(e,64);
   }
   int target=(round+5)%6+1;
   char name[16];snprintf(name,16,"0%d.wav",target);
   check(e,target,name);
 }
 nanosleep(&settle,NULL);check(e,1,"01.wav");
 puts("PASS recovered dropped highlight, 48 quick taps, last selection persisted");
 e->dispatcher(e,1,0,0,NULL,0);dlclose(l);
 puts("PASS all six file rows, WAV and MP3 selections, release, page changes, empty row, host echo and idle suppression");
}
