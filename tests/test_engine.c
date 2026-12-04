#include "engine.h"
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static double render_energy(const mpc_engine_t *e, void *d, int blocks) {
    int16_t pcm[256*2];
    double sum=0;
    for (int j=0;j<blocks;j++) {
        e->render(d,pcm,256);
        for(int i=0;i<512;i++) sum += abs(pcm[i]);
    }
    return sum;
}
static void run_test(const char *directory) {
    const mpc_engine_t *e=mpc_engine();
    assert(e && e->create && e->render && e->get_param);
    void *d=e->create(directory);assert(d);
    char b[80]={0};assert(e->get_param(d,"status",b,sizeof b));
    assert(strcmp(b,"Loaded")==0);

    e->set_param(d,"deck_play","On");
    double open=render_energy(e,d,80);
    assert(open>10000);
    e->set_param(d,"fader","0");
    render_energy(e,d,20);
    double closed=render_energy(e,d,40);
    assert(closed<1); /* crossfader truly gates both stereo channels */
    e->set_param(d,"fader","100");
    assert(render_energy(e,d,80)>10000);

    const char *pat[]={"Baby","Forward","Chirp","Transform","Flare","Crab","Tear"};
    for(int p=0;p<7;p++) {
        e->set_param(d,"pattern",pat[p]);
        assert(render_energy(e,d,40)>0);
    }

    e->set_param(d,"pattern","Manual");
    e->set_param(d,"touch","On");
    e->set_param(d,"scratch","-2.7");
    assert(render_energy(e,d,8)>0);
    /* Exercise a simulated touch angle crossing the 0/1 seam. */
    e->set_param(d,"platter","0.97");
    render_energy(e,d,1);
    e->set_param(d,"platter","0.03");
    assert(render_energy(e,d,8)>0);
    e->set_param(d,"platter","0.99");
    assert(render_energy(e,d,8)>0);
    e->set_param(d,"touch","Off");

    e->set_param(d,"curve","Smooth");
    e->set_param(d,"hamster","On");
    e->set_param(d,"fader","0");
    assert(render_energy(e,d,16)>0);
    e->set_param(d,"slot","2");
    assert(render_energy(e,d,16)>0);
    e->set_param(d,"reset","On");
    e->set_param(d,"slot","8");
    int16_t pcm[512*2]; e->render(d,pcm,512);
    for(int i=0;i<1024;i++)assert(pcm[i]==0);
    e->destroy(d);
    printf("PASS: WAV stereo, seven patterns, forward/reverse touch, platter wrap, crossfader cut, hamster, slot change, cue reset, empty slot.\n");
}
int main(int argc,char **argv){if(argc!=2){fprintf(stderr,"Usage: %s <samples dir>\n",argv[0]);return 2;}run_test(argv[1]);}
