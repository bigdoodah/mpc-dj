/* Build 2008 can be supplied for a direct regression/upgrade check.
   Use sparse and chromatic maps, known cue positions, old and new projects. */
#define main prior_test
#include "test_touch_midi.c"
#undef main
#include "vs_project_state.h"
#include <stddef.h>
static void check(Effect*e,int i,const char*w){
 char text[80]={0};
 for(int k=0;k<300;k++){
    pump(e);e->dispatch(e,7,i,0,text,0);if(strstr(text,w))return;wait_ms(5);
 }
 fprintf(stderr,"%d expected %s got %s\n",i,w,text);exit(1);
}
static void tap(Effect*e,int i){e->set(e,i,1);pump(e);e->set(e,i,0);}
static void cue(Effect*e,int i){tap(e,i<4?85+i:182+i-4);}
static void note(Effect*e,int n){uint8_t m[]={0x90,n,100};cc(e,m);pump(e);m[0]=0x80;cc(e,m);pump(e);}
static void pos(Effect*e,float p){
 if(fabs(e->get(e,151)-p)>.003){fprintf(stderr,"position %f expected %f\n",e->get(e,151),p);exit(1);}
}
#include "five_index.h"
static void send(Effect*e,int st,int key,int value){
    uint8_t msg[]={st,key,value};cc(e,msg);pump(e);
}
static void learn_range(Effect*e,int first,int last){
    tap(e,DJ_STRIP_LEARN);note(e,first);note(e,last);
}
static void mode(Effect*e,int wanted,int accepted){
    e->set(e,DJ_STRIP_MODE,wanted*.5f);pump(e);
    T(e->get(e,DJ_STRIP_MODE)==accepted*.5f);
}
static void cap(Effect*e,float expected){
    T(fabs(e->get(e,7)-expected)<.001);
    T(fabs(e->get(e,247)-expected)<.001);
}
static void hit8(Effect*e,const int pad[8],float fader){
    for(int i=0;i<8;i++){
        note(e,pad[i]);pos(e,.05f*(i+1));
        T(fabs(e->get(e,DJ_CUE_NO)*8-(i+1))<.001);
        cap(e,fader);
    }
}
static void coexist(Effect *e,const int pad[8]){
    learn_range(e,0,15);check(e,DJ_STRIP_STATUS,"Ch1  0-15");
    for(int j=1;j<=2;j++){
        mode(e,j,j);
        send(e,0x90,0,100);cap(e,0);
        hit8(e,pad,0);
        send(e,0x80,0,64);pump(e);pump(e);cap(e,j==1?0:1);
        for(int k=1;k<16;k++){
            send(e,0x90,k,96);for(int r=0;r<18;r++)pump(e);
            cap(e,k/15.f);pos(e,.4);T(e->get(e,DJ_CUE_NO)==1.f);
            send(e,0x90,k,0);
        }
        pump(e);pump(e);hit8(e,pad,1);
    }
}
int main(int argc,char**argv){
    T(argc==3);void*lib=dlopen(argv[1],RTLD_NOW);T(lib);
    Effect*(*factory)(Master)=dlsym(lib,"VSTPluginMain");T(factory);
    Effect*e=factory(host);T(e&&e->id==0x566e5254);check(e,18,"1.wav");
    const int defaults[]={24,26,28,29,31,33,35,36},custom[]={24,25,26,27,28,29,30,31};
    if(!strcmp(argv[2],"restore")){
        FILE*f=fopen("strip.bin","rb");T(f);vs_project_snapshot state={0};
        size_t n=fread(&state,1,sizeof state,f);fclose(f);T(n==state.bytes);
        T(e->dispatch(e,24,0,n,&state,0));for(int j=0;j<30;j++){pump(e);wait_ms(5);}
        T(e->get(e,DJ_STRIP_MODE)==0.f);check(e,DJ_STRIP_STATUS,"busy");
        mode(e,1,0);mode(e,2,0);hit8(e,defaults,1);coexist(e,defaults);
        puts("PASS old conflicting strip disabled on recall, eight original cue marks and both safe modes verified");
    }else{
        for(int i=0;i<8;i++){e->set(e,151,.05f*(i+1));e->set(e,84,1);cue(e,i);}
        hit8(e,defaults,1);learn_range(e,24,39);
        if(!strcmp(argv[2],"old")){
            T(e->version==2008);mode(e,1,1);note(e,24);cap(e,0);pos(e,.4);
            puts("REPRODUCED 2008 A01 closed fader instead of selecting cue 1");
            send(e,0xb0,2,127);void*buf=NULL;intptr_t n=e->dispatch(e,23,0,0,&buf,0);T(n>0);
            FILE*f=fopen("strip.bin","wb");T(f&&fwrite(buf,n,1,f)==1);fclose(f);
        }else{
            T(e->version==2012);check(e,DJ_STRIP_STATUS,"24-39 busy > 0-15");
            mode(e,1,0);mode(e,2,0);hit8(e,defaults,1);
            learn_range(e,39,23);check(e,DJ_STRIP_STATUS,"busy");
            mode(e,2,0);hit8(e,defaults,1);
            /* Both ends unused, but an assigned pad lies between them. */
            learn_range(e,23,25);mode(e,1,0);mode(e,2,0);
            hit8(e,defaults,1);coexist(e,defaults);
            tap(e,248);note(e,24);hit8(e,custom,1);coexist(e,custom);
            /* A later pad remap claims the old strip range, even while held. */
            send(e,0x90,0,127);tap(e,248);note(e,0);mode(e,2,0);
            const int zero[]={0,1,2,3,4,5,6,7};
            hit8(e,zero,1);check(e,DJ_STRIP_STATUS,"busy");
            tap(e,248);note(e,24);learn_range(e,0,15);mode(e,2,2);
            /* Reserve a new external cue mapping on channel 1, then switch profiles. */
            e->set(e,172,5.f/21);tap(e,173);note(e,7);mode(e,2,0);
            check(e,DJ_STRIP_STATUS,"busy");note(e,7);pos(e,.05);
            e->set(e,171,1.f/3);mode(e,2,2);e->set(e,171,0);mode(e,1,0);
            puts("PASS all eight pads, strip sweeps, both release modes, interior conflicts, remapping and MIDI profiles");
        }
    }
    e->dispatch(e,1,0,0,NULL,0);dlclose(lib);return 0;
}
