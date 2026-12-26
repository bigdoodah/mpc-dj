/* Native/ARM64 VST integration: no assumptions about a hardware input port. */
#define main unused_touch_midi_main
#include "test_touch_midi.c"
#undef main
#include "dj_mapping.h"
#include "five_index.h"

enum { PROFILE=171,TARGET,LEARN,CLEAR,SAVE,CANCEL,MODE,SENS,INVERT,STATUS,BINDING };
static void send(Effect*e,int st,int n,int v){
    unsigned char m[]={st,n,v};cc(e,m);pump(e);
}
static void tap(Effect*e,int p){e->set(e,p,1);pump(e);e->set(e,p,0);pump(e);}
static void note(Effect*e,int ch,int n){send(e,0x90|ch,n,100);send(e,0x80|ch,n,0);}
static void display(Effect*e,int p,char out[24]){
    memset(out,0,24);T(e->dispatch(e,7,p,0,out,0)==1);
}
static void has(Effect*e,int p,const char*w){
    char s[24];display(e,p,s);
    if(!strstr(s,w))fprintf(stderr,"parameter %d expected '%s', got '%s'\n",p,w,s);
    T(strstr(s,w));
}
static void select_profile(Effect*e,int p){e->set(e,PROFILE,p/(float)(DJ_PROFILES-1));pump(e);}
static void target(Effect*e,int a){e->set(e,TARGET,a/(float)(DJ_COUNT-1));pump(e);}
static void learn(Effect*e,int a,int st,int key,int value,const char*binding){
    target(e,a);tap(e,LEARN);send(e,st,key,value);
    has(e,BINDING,binding);has(e,STATUS,"Assigned");
    if((st&0xf0)==0x90)send(e,(st&15)|0x80,key,0);
}
static void learn_ends(Effect*e,int ch,int lo,int hi){
    tap(e,DJ_STRIP_LEARN);note(e,ch,lo);note(e,ch,hi);
}
static void pitch(Effect*e,double pct){
    double actual=e->get(e,4)*40.-20.;
    if(fabs(actual-pct)>.0061)fprintf(stderr,"pitch %.5f expected %.5f\n",actual,pct);
    T(fabs(actual-pct)<=.0061);
}
static void fader(Effect*e,double f){T(fabs(e->get(e,7)-f)<.002);}
static void cues(Effect*e,double f){
    const int a[]={24,26,28,29,31,33,35,36};
    for(int i=0;i<8;i++){
        note(e,i%2,a[i]);
        T(fabs(e->get(e,151)-.05*(i+1))<.003);
        T(fabs(e->get(e,DJ_CUE_NO)*8-i-1)<.001);
        fader(e,f);
    }
}
static void bend(Effect*e,int ch,int raw){send(e,0xe0|ch,raw&127,(raw>>7)&127);}
static void store_cues(Effect*e){
    for(int i=0;i<8;i++){e->set(e,151,.05f*(i+1));e->set(e,84,1);tap(e,i<4?85+i:182+i-4);}
}
int main(int argc,char**argv){
    T(argc==2);
    void*lib=dlopen(argv[1],RTLD_NOW);T(lib);
    Effect*(*factory)(Master)=dlsym(lib,"VSTPluginMain");T(factory);
    Effect*e=factory(host);T(e&&e->id==0x566e5254&&e->parameters==3403);
    e->dispatch(e,0,0,0,NULL,0);
    for(int i=0;i<100;i++){pump(e);wait_ms(5);}
    has(e,18,"1.wav");
    store_cues(e);cues(e,1);

    /* Inactive profile reserves note 7 on ch1. Current profile is empty.
       Same numeric controller ID in CC namespace must not reserve a note. */
    select_profile(e,1);learn(e,DJ_CUE1,0x90,7,100,"CH 1 / Note 7");
    learn(e,DJ_TOUCH,0xb0,0,127,"CH 1 / CC 0");
    send(e,0xb0,0,0);
    learn(e,DJ_FADER,0xe1,0,64,"CH 2 / Pitch bend");
    select_profile(e,0);
    char s[24];display(e,DJ_STRIP_STATUS,s);
    int lo=-1,hi=-1;
    printf("Reported range: %s\n",s);
    T(sscanf(s,"Try MIDI %d-%d",&lo,&hi)==2&&hi-lo==15&&!(lo<=7&&7<=hi));
    printf("Auto-suggested range with inactive profile reservation: %d-%d\n",lo,hi);

    /* Channel-specific reservation: a ch2 note-7 strip can be deliberately
       learned, but ch1 warns about another profile. Active profile still
       decides routing, no silently overwritten external controls. */
    learn_ends(e,1,0,15);has(e,DJ_STRIP_STATUS,"Ch2  0-15");
    T(e->get(e,DJ_STRIP_MODE)==.5f);
    learn_ends(e,0,0,15);has(e,DJ_STRIP_STATUS,"alt clash");
    select_profile(e,1);T(e->get(e,DJ_STRIP_MODE)==0);has(e,DJ_STRIP_STATUS,"busy");
    select_profile(e,0);
    learn_ends(e,0,24,39);T(e->get(e,DJ_STRIP_MODE)==0);has(e,DJ_STRIP_STATUS,"busy");
    cues(e,1);
    /* A 128-note request cannot fit. Show the actual proposed shorter
       count, leave the strip disabled and preserve original pad routing. */
    learn_ends(e,0,0,127);T(e->get(e,DJ_STRIP_MODE)==0);
    display(e,DJ_STRIP_STATUS,s);int a,b,n;
    T(sscanf(s,"busy %d-%d (%d notes)",&a,&b,&n)==3&&n==b-a+1&&n<128);
    cues(e,1);
    learn_ends(e,0,lo,hi);T(e->get(e,DJ_STRIP_MODE)==.5f);
    /* Switching profiles retains the suggested range; inactive reservation
       is now active and its cue routing still works. */
    select_profile(e,1);T(e->get(e,DJ_STRIP_MODE)==.5f);
    send(e,0x90,lo,100);fader(e,0);cues(e,0);
    note(e,0,7);T(fabs(e->get(e,151)-.05f)<.003);fader(e,0);
    send(e,0x80,lo,0);note(e,0,hi);fader(e,1);cues(e,1);

    /* Native bend is opt-in. Learned DJ FADER on ch2 has priority; all
       other bend channels route to the deck when Pitch Fader is selected. */
    T(e->get(e,DJ_BEND_MODE)==0);pitch(e,0);bend(e,0,16383);pitch(e,0);
    e->set(e,DJ_BEND_MODE,.5f);pump(e);
    bend(e,0,0);pitch(e,-8);fader(e,1);
    bend(e,1,0);pitch(e,-8);fader(e,0);
    bend(e,0,8192);pitch(e,0);fader(e,0);
    bend(e,1,16383);pitch(e,0);fader(e,1);
    /* Key 37 mod wheel and screen fader remain independent. */
    e->set(e,96,1);pump(e);
    send(e,0xb0,1,64);fader(e,64./127.);pitch(e,0);
    bend(e,0,16383);pitch(e,8);fader(e,64./127.);
    tap(e,30);pitch(e,0);fader(e,64./127.);
    e->set(e,7,1);pump(e);cues(e,1);

    /* Clear only the explicit external bend binding: ch2 now reaches pitch.
       The cue and strip are untouched. */
    target(e,DJ_FADER);tap(e,CLEAR);has(e,BINDING,"Not assigned");
    bend(e,1,16383);pitch(e,8);fader(e,1);
    bend(e,1,8192);pitch(e,0);fader(e,1);cues(e,1);
    void *p=NULL;intptr_t bytes=e->dispatch(e,23,0,0,&p,0);T(bytes>0&&p);
    void *copy=malloc(bytes);T(copy);memcpy(copy,p,bytes);
    e->set(e,DJ_STRIP_MODE,0);e->set(e,DJ_BEND_MODE,0);pump(e);
    T(e->dispatch(e,24,0,bytes,copy,0)==1);free(copy);pump(e);
    T(e->get(e,DJ_STRIP_MODE)==.5f&&e->get(e,DJ_BEND_MODE)==.5f);
    cues(e,1);
    e->dispatch(e,1,0,0,NULL,0);dlclose(lib);
    puts("PASS all eight cues across channels, safe auto-range/profile switch, short/exhausted feedback, bend priority, CC1, project recall");
    return 0;
}
