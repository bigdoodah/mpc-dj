#define _POSIX_C_SOURCE 200809L
#include "scratch_midi.h"
#include <dlfcn.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
typedef struct Effect Effect;
typedef intptr_t (*Master)(Effect*,int32_t,int32_t,intptr_t,void*,float);
struct Effect{
 int32_t magic;Master dispatch;
 void(*process)(Effect*,float**,float**,int32_t);
 void(*set)(Effect*,int32_t,float);float(*get)(Effect*,int32_t);
 int32_t programs,parameters,inputs,outputs,flags;intptr_t r1,r2;
 int32_t latency,quality,offq;float io;void*object,*user;int32_t id,version;
 void(*render)(Effect*,float**,float**,int32_t);
};
typedef struct{int32_t type,byteSize,deltaFrames,flags,noteLength,noteOffset;uint8_t midiData[4],rest[4];} Midi;
typedef struct{int32_t count;intptr_t reserved;const void*events[2];} Events;
#define T(c) do{if(!(c)){fprintf(stderr,"MIDI line %d: %s\n",__LINE__,#c);exit(2);}}while(0)
static intptr_t host(Effect*e,int32_t op,int32_t i,intptr_t v,void*p,float x){
 (void)e;(void)op;(void)i;(void)v;(void)p;(void)x;return 1;
}
static void wait_ms(int ms){const struct timespec ts={ms/1000,(ms%1000)*1000000L};nanosleep(&ts,NULL);}
static void pump(Effect*e){float l[128],r[128],*o[]={l,r};e->render(e,NULL,o,128);}
/* Allow the existing SC1000 brake to settle before checking silence. */
static double tail_energy(Effect*e){
 float l[128],r[128],*out[]={l,r};
 double energy=0.;
 for(int j=0;j<600;j++){
    e->render(e,NULL,out,128);
    if(j>=590)for(int k=0;k<128;k++)energy+=fabs(l[k])+fabs(r[k]);
 }
 return energy;
}
static void xy(Effect*e,double a){e->set(e,48,.5+.4*cos(a));e->set(e,49,.5+.4*sin(a));}
static void cc(Effect*e,const unsigned char *b){
 Midi m={.type=1,.byteSize=sizeof m,.midiData={b[0],b[1],b[2],0}};
 Events x={.count=1,.events={&m,NULL}};T(e->dispatch(e,25,0,0,&x,0)==1);
}
int main(int argc,char**argv){
 T(argc==3);void*lib=dlopen(argv[1],RTLD_NOW);T(lib);
 Effect*(*factory)(Master)=dlsym(lib,"VSTPluginMain");T(factory);
 Effect*e=factory(host),*r=factory(host);T(e&&r&&e->version==2012);
 T(e->parameters==3403&&e->id==0x566e5254);
 char brand[64]={0};
 T(e->dispatch(e,45,0,0,brand,0)&&!strcmp(brand,"MPC DJ"));
 T(e->dispatch(e,48,0,0,brand,0)&&!strcmp(brand,"MPC DJ"));
 T(e->dispatch(e,47,0,0,brand,0)&&!strcmp(brand,"VinylG2"));
 e->dispatch(e,0,0,0,NULL,0);wait_ms(120);
 for(int i=0;i<3;i++){
    e->set(e,36,1);pump(e);e->set(e,37,1);pump(e);
 }
 e->set(e,11,1);for(int i=85;i<=88;i++)e->set(e,i,1);
 e->set(e,151,.44f);xy(e,.2);pump(e);
 for(int k=1;k<=10;k++){xy(e,.2+k*.08);if(k==3)e->set(e,7,0);if(k==8)e->set(e,7,1);for(int j=0;j<6;j++)pump(e);}
 for(int k=1;k<=7;k++){xy(e,1.-k*.12);for(int j=0;j<6;j++)pump(e);}
 e->set(e,48,.5);e->set(e,49,.5);pump(e);
 wait_ms(60);e->dispatch(e,1,0,0,NULL,0);
 FILE*f=fopen(argv[2],"rb");T(f);
 int edges=0;
 unsigned char b[3];unsigned buttons=0,n=0;int grabs=0,ups=0,anchor=0,plus=0,minus=0,cut=0;
 while(fread(b,1,3,f)==3){
    T(b[0]==0xbf&&++n<90);
    if(b[1]>=VS_CC_PLAY&&b[1]<=VS_CC_HOT4)buttons|=1u<<(b[1]-VS_CC_PLAY);
    if(b[1]==VS_CC_FADER&&b[2]==0)cut=1;
    if(b[1]==VS_CC_RATE_HI&&b[2]>65)plus=1;
    if(b[1]==VS_CC_RATE_HI&&b[2]<62)minus=1;
    cc(r,b);
    if(b[1]==VS_CC_MOTOR&&(b[2]==VS_MOTOR_PLAY||b[2]==VS_MOTOR_STOP)){
        int play=(edges++%2)==0;
        T(b[2]==(play?126:1));
        pump(r);T((r->get(r,2)>.5f)==play);
        double energy=tail_energy(r);
        printf("CC109 %d audio tail %.4f\n",b[2],energy);
        T(play?energy>1.:energy<.01);
        buttons|=play?1u:2u;
    }
    if(b[1]==VS_CC_GRAB){
        pump(r);
        if(b[2]){grabs++;anchor=fabs(r->get(r,151)-.44)<.002;}
        else ups++;
    }
    if(b[1]==VS_CC_RATE_LO)for(int k=0;k<6;k++)pump(r);
 }
 fclose(f);
 T(edges==6&&buttons==127&&grabs==1&&ups==1&&anchor&&plus&&minus&&cut);
 /* Earlier projects still use separate CC triggers. Snapshots alone
  * must not start a previously stopped deck. */
 unsigned char legacy[]={0xbf,109,127};
 cc(r,legacy);pump(r);T(r->get(r,2)<.01f);
 legacy[1]=111;cc(r,legacy);pump(r);T(r->get(r,2)>.99f);
 legacy[1]=112;cc(r,legacy);pump(r);T(r->get(r,2)<.01f);
 r->dispatch(r,1,0,0,NULL,0);dlclose(lib);
 printf("PASS %u routed CCs: seven buttons, both scratch directions, sample anchor, cuts, and release\n",n);
 return 0;
}
