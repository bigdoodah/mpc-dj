#define main unused_midi_main
#include "test_touch_midi.c"
#undef main
#include "precision_wave.h"
#include <stdatomic.h>
static atomic_int publications, audio_publications;
static _Thread_local int rendering;
static intptr_t observe(Effect*e,int32_t op,int32_t i,intptr_t v,void*p,float x){
    if(op==0&&i>=VS_PRECISION_FIRST&&i<VS_PRECISION_TOTAL){
        atomic_fetch_add(&publications,1);
        if(rendering)atomic_fetch_add(&audio_publications,1);
    }
    return host(e,op,i,v,p,x);
}
int main(int argc,char**argv){
    enum{N=4099};
    float pcm[2*N];VSPrecisionPeak peaks[VS_PRECISION_SAMPLES];
    for(int i=0;i<N;i++){pcm[2*i]=(float)((i*47)%101-50)/64;pcm[2*i+1]=(float)((i*83)%127-63)/64;}
    pcm[246]=1;pcm[601]=-1;
    for(unsigned w=VS_PRECISION_DECK;w<=VS_PRECISION_SAMPLES;w+=VS_PRECISION_SAMPLES-VS_PRECISION_DECK){
        vs_precision_peaks(pcm,N,peaks,w);
        for(unsigned i=0;i<w;i++){
            unsigned a=N*i/w,b=N*(i+1)/w;float lo=1,hi=-1;
            for(unsigned j=2*a;j<2*b;j++){lo=fminf(lo,pcm[j]);hi=fmaxf(hi,pcm[j]);}
            T(peaks[i].low==lo&&peaks[i].high==hi);
        }
    }
    float shortclip[]={.125f,.25f,-.75f,-.5f};
    vs_precision_peaks(shortclip,2,peaks,VS_PRECISION_SAMPLES);
    for(unsigned i=0;i<VS_PRECISION_SAMPLES;i++){unsigned j=2*i/VS_PRECISION_SAMPLES;T(peaks[i].low==shortclip[2*j]&&peaks[i].high==shortclip[2*j+1]);}
    vs_precision_peaks(NULL,0,peaks,VS_PRECISION_SAMPLES);
    for(unsigned i=0;i<VS_PRECISION_SAMPLES;i++)T(peaks[i].low==0&&peaks[i].high==0);
    puts("PASS exact full-coverage signed stereo extrema, impulse, short clip and empty clip");
    T(argc==2);void*lib=dlopen(argv[1],RTLD_NOW);T(lib);
    Effect*(*factory)(Master)=dlsym(lib,"VSTPluginMain");T(factory);
    Effect*e=factory(observe);T(e&&e->parameters==VS_WAVE_TOUCH_TOTAL&&e->version==2012);
    e->dispatch(e,0,0,0,NULL,0);
    for(int i=0;i<100;i++){rendering=1;pump(e);rendering=0;wait_ms(5);}
    T(atomic_load(&publications)>0);
    float before=e->get(e,VS_PRECISION_FIRST);
    T(before<.49f);
    for(int i=VS_PRECISION_FIRST;i<VS_PRECISION_TOTAL;i++){
        float old=e->get(e,i);T(e->dispatch(e,26,i,0,NULL,0)==0);
        e->set(e,i,old>.5f?0:1);T(e->get(e,i)==old);
    }
    int published=atomic_load(&publications);
    for(int i=0;i<100;i++){rendering=1;pump(e);rendering=0;wait_ms(5);}
    T(atomic_load(&publications)==published&&atomic_load(&audio_publications)==0);
    T(e->get(e,VS_PRECISION_FIRST)==before);
    e->dispatch(e,1,0,0,NULL,0);dlclose(lib);
    puts("PASS VST display publication, all 2828 read-only outputs, no audio-thread peak notifications or unchanged-data republishing");
}
