/* Host-level state and MIDI timing test for the custom VST2 Gen2 bridge. */
#define _POSIX_C_SOURCE 200809L
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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
 float ioRatio;void*object,*user;
 int32_t uniqueID,version;void(*processReplacing)(AEffect*,float**,float**,int32_t);
 void(*processDoubleReplacing)(AEffect*,double**,double**,int32_t);char future[56];
};
typedef struct {
  int32_t type,byteSize,deltaFrames,flags,noteLength,noteOffset;
  unsigned char midiData[4];char reserved[4];
} VstMidiEventFixture;
typedef struct {int32_t numEvents;intptr_t reserved;const void*events[2];} VstEventsFixture;
static intptr_t master(AEffect *f,int32_t op,int32_t i,intptr_t v,void*p,float x){(void)f;(void)op;(void)i;(void)v;(void)p;(void)x;return 1;}
#define OK(x) do{if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);return 2;}}while(0)
static int evsend(AEffect *f,int delta,int status,int d1,int d2){
 VstMidiEventFixture m={.type=1,.byteSize=sizeof(VstMidiEventFixture),.deltaFrames=delta,.midiData={(unsigned char)status,(unsigned char)d1,(unsigned char)d2,0}};
 VstEventsFixture ev={.numEvents=1,.reserved=0,.events={&m,NULL}};
 return (int)f->dispatcher(f,25,0,0,&ev,0);
}
static void play(AEffect*f,int n,float*l,float*r){float*o[]={l,r};f->processReplacing(f,NULL,o,n);}
int main(int argc,char **argv){
 OK(argc==2);
 void *lib=dlopen(argv[1],RTLD_NOW);if(!lib){fprintf(stderr,"dlopen: %s\n",dlerror());return 2;}
 AEffect*(*create)(Master)=dlsym(lib,"VSTPluginMain");OK(create);
 AEffect*f=create(master);OK(f&&f->numParams==3403&&f->numOutputs==2&&(f->flags & (1<<5)));
 /* Save plugin state and restore it in a second plugin instance. */
 f->setParameter(f,1,1.f); /* Tear */
 f->setParameter(f,7,.85f);
 f->setParameter(f,29,1.f); /* ±16 pitch range */
 f->setParameter(f,96,1.f); /* CC1 mod wheel -> fader */
 f->setParameter(f,117,0.f); /* retired slot is ignored */
 f->setParameter(f,118,.6f); /* Custom cut-in */
 void *buffer=NULL;
 intptr_t bytes=f->dispatcher(f,23,0,0,&buffer,0);
 OK(bytes>8000&&bytes<70000&&buffer);
 void *copy=malloc((size_t)bytes);OK(copy);memcpy(copy,buffer,(size_t)bytes);
 AEffect*g=create(master);OK(g);
 OK(g->dispatcher(g,24,0,bytes,copy,0)==1);
 OK(g->getParameter(g,1)<.01f); /* Patterns are performance gates; not latched in saved projects. */
 OK(g->getParameter(g,7)>.83f&&g->getParameter(g,7)<.87f);
 OK(g->getParameter(g,29)>.98f);
 OK(g->getParameter(g,96)>.98f); /* retained across project save */
 OK(g->getParameter(g,117)<.01f && g->getParameter(g,118)>.59f && g->getParameter(g,118)<.61f);
 ((unsigned char*)copy)[100]^=7; /* reject corrupted chunk */
 OK(g->dispatcher(g,24,0,bytes,copy,0)==0);
 free(copy);
 /* Generate audio from the temporary generated test tone next to the .so. */
 g->setParameter(g,1,0.f);g->setParameter(g,7,1.f);g->setParameter(g,2,1.f);
 float l[1024],r[1024];for(int i=0;i<8;i++)play(g,1024,l,r);
 double initial=0;for(int i=0;i<1024;i++)initial+=fabs(l[i]);
OK(initial>.01);
 /* An event beyond the first processing block must be delayed until later. */
 OK(evsend(g,600,0xb0,2,0));
 play(g,512,l,r);OK(g->getParameter(g,7)>.98f);
 play(g,512,l,r);OK(g->getParameter(g,7)<.01f);
 double tail=0;for(int i=256;i<512;i++)tail+=fabs(l[i]);
 fprintf(stderr,"MIDI tail energy=%g, baseline=%g\n",tail,initial);
 /* Allow the SC gain ramp to complete across its fixed quantum. */
 OK(tail<initial*.20);
 play(g,512,l,r);double settled=0;for(int i=0;i<512;i++)settled+=fabs(l[i]);OK(settled<.01);
 /* CC pattern selection and pad slot notes are MIDI, not merely UI automation. */
 OK(evsend(g,0,0xb0,4,127));
 OK(evsend(g,128,0x90,81,100));
 play(g,512,l,r);
 OK(g->getParameter(g,1)>.98f);
 OK(g->getParameter(g,0)>.13f&&g->getParameter(g,0)<.16f);
 /* Live VST setup on two non-overlapping banks, including a fresh instance. */
 char display[32]={0};
 f->setParameter(f,0,0);
 const char *titles[]={"Double Punch", "Pullback Tear", "Swing Chirps", "Split Return", "Crab Return", "Triplet Rise", "Swing Orbit", "Stutter Flare", "Chirp Mirror", "Reverse Crab", "Scribble Drag", "Stop Time", "Swing Doubles", "Flare Ladder", "Reverse Drag", "Stab Finish", "Autobahn Relay", "Triplet Orbit", "Scribble Switch", "Crab Counter", "Five Over Four", "Stutter Weave", "Flare Cascade", "Reverse Ladder", "Speed Break", "Orbit Exchange", "Drag to Sprint", "Cross Rhythm", "Cut Conversation", "Double Time", "Backspin Relay", "Grand Finale"};
 for(int bank=0;bank<2;bank++){
    f->setParameter(f,237+bank*5,1.f);
    for(int i=0;i<16;i++){
      OK(evsend(f,0,0x93,bank?108+i:79+i,102));OK(evsend(f,30,0x83,bank?108+i:79+i,0));
      play(f,64,l,r);
    }
    f->dispatcher(f,7,241+bank*5,0,display,0);OK(strstr(display,"SAVE PROJECT"));
 }
 bytes=f->dispatcher(f,23,0,0,&buffer,0);OK(bytes>0);
 AEffect*h=create(master);OK(h);
 OK(h->dispatcher(h,24,0,bytes,buffer,0)==1);
 for(int i=0;i<32;i++){
    int note=i<16?79+i:108+i-16;
    OK(evsend(h,0,0x93,note,108));OK(evsend(h,17,0x83,note,0));play(h,64,l,r);
    h->dispatcher(h,7,204,0,display,0);OK(!strcmp(display,titles[i]));
    h->setParameter(h,74,1.f);play(h,64,l,r);
    h->dispatcher(h,7,204,0,display,0);OK(!strcmp(display,"Manual"));
    h->setParameter(h,205+i,1.f);play(h,64,l,r);
    h->dispatcher(h,7,204,0,display,0);OK(!strcmp(display,titles[i]));
 }
 h->dispatcher(h,1,0,0,NULL,0);
 puts("PASS C/D VST MIDI Learn, state recall on a new instance, 32 MIDI and touchscreen parameters, stop");
 g->dispatcher(g,1,0,0,NULL,0);
 f->dispatcher(f,1,0,0,NULL,0);
 dlclose(lib);
 puts("PASS: 3403-param VST2 (573 legacy + 2828 read-only), project chunk save/restore/checksum, delta-frame MIDI replay, Bank B slot trigger and CC patterns.");
 return 0;
}
