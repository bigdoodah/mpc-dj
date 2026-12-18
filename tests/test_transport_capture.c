#define main previous_suite
#include "test_touch_midi.c"
#undef main
#include "five_index.h"
static struct { double pos,rate,ns,ppq,tempo,bar,start,end;int32_t n,d,s0,s1,t,flags; } time_info={.rate=44100,.tempo=85,.flags=1536};
static intptr_t master_time(Effect*e,int32_t op,int32_t i,intptr_t v,void*p,float x){
    return op==7?(intptr_t)&time_info:host(e,op,i,v,p,x);
}
static void press(Effect*e,int i){e->set(e,i,1);e->set(e,i,0);pump(e);}
static void status(Effect*e,int expected){
    for(int i=0;i<10;i++){pump(e);T((e->get(e,2)>.5f)==expected);}
}
int main(int argc,char**argv){
    T(argc==3);void*h=dlopen(argv[1],RTLD_NOW);T(h);
    Effect*(*make)(Master)=dlsym(h,"VSTPluginMain");T(make);
    Effect*e=make(master_time);T(e&&e->get(e,DJ_FOLLOW)==1);
    e->dispatch(e,0,0,0,NULL,0);wait_ms(120);status(e,0);
    time_info.flags|=2;status(e,1);press(e,37);status(e,0);press(e,36);status(e,1);
    time_info.flags&=~2;status(e,0);
    e->set(e,DJ_FOLLOW,0);time_info.flags|=2;status(e,0);
    press(e,36);status(e,1);press(e,37);status(e,0);
    time_info.flags&=~2;status(e,0);wait_ms(80);e->dispatch(e,1,0,0,NULL,0);
    FILE*f=fopen(argv[2],"rb");T(f);
    unsigned char raw[4][3];T(fread(raw,1,sizeof raw,f)==sizeof raw);T(fgetc(f)==EOF);fclose(f);
    for(int j=0;j<4;j++){
        T(raw[j][0]==0xbf&&raw[j][1]==109&&raw[j][2]==((j==0||j==3)?1:126));
    }
    e=make(master_time);T(e);status(e,0);
    time_info.flags|=2;status(e,1);
    cc(e,raw[0]);status(e,0);T(tail_energy(e)<.01);
    cc(e,raw[1]);status(e,1);T(tail_energy(e)>1.);
    time_info.flags&=~2;status(e,0);
    e->set(e,DJ_FOLLOW,0);time_info.flags|=2;status(e,0);
    cc(e,raw[2]);status(e,1);T(tail_energy(e)>1.);
    cc(e,raw[3]);status(e,0);T(tail_energy(e)<.01);
    e->dispatch(e,1,0,0,NULL,0);dlclose(h);
    puts("PASS host transport ON and OFF. Four deck taps produced exactly four channel 16 CC109 events. All replayed with correct PCM, no transport duplicates.");
    return 0;
}
