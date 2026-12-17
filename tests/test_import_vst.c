#define main prior_test
#include "test_touch_midi.c"
#undef main

static void expect_text(Effect *e,int id,const char *wanted){
    char text[128]={0};
    for(int i=0;i<200;i++){
        pump(e);e->dispatch(e,7,id,0,text,0);
        if(strstr(text,wanted))return;
        wait_ms(10);
    }
    fprintf(stderr,"Import parameter %d expected %s, got %s\n",id,wanted,text);
    exit(2);
}
int main(int argc,char **argv){
    T(argc==2);
    void *lib=dlopen(argv[1],RTLD_NOW);T(lib);
    Effect*(*factory)(Master)=dlsym(lib,"VSTPluginMain");T(factory);
    Effect *e=factory(host);T(e&&e->version==1500);
    expect_text(e,13,"Samples");
    e->set(e,13,1.f/3);expect_text(e,150,"1.5.0 C2 Internal");expect_text(e,19,"NVMe");expect_text(e,20,"Storage");
    e->set(e,92,1);expect_text(e,18,"key.wav");
    e->set(e,90,1);expect_text(e,16,"Select Audition");
    e->set(e,28,1);expect_text(e,31,"key.wav");
    e->set(e,36,1);T(tail_energy(e)>0.1);
    e->set(e,24,1);expect_text(e,150,"1.5.0 C2 Internal");expect_text(e,19,"NVMe");
    e->set(e,91,1);expect_text(e,18,"live.wav");
    e->set(e,28,1);expect_text(e,31,"live.wav");
    e->dispatch(e,1,0,0,NULL,0);dlclose(lib);
    puts("PASS: VST Import controls, Key storage WAV playback and switching to Live NVMe.");
    return 0;
}
