/* Regression: scratch slider and CC must affect SOUND, not just parameter readout. */
#include "engine.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static long diff_audio(const mpc_engine_t*e, void *a, void*b){
    int16_t l[1024],r[1024]; long diff=0;
    for(int n=0;n<6;n++){
        e->render(a,l,512);e->render(b,r,512);
        for(int i=0;i<1024;i++)diff+=labs((long)l[i]-(long)r[i]);
    }
    return diff;
}
int main(int argc,char**argv){
    assert(argc==3);
    const mpc_engine_t *e=mpc_engine();
    void *base=e->create(argv[1]),*scratch=e->create(argv[1]);assert(base&&scratch);
    char status[128];e->get_param(scratch,"status",status,sizeof status);assert(strcmp(status,"Loaded")==0);
    e->set_param(scratch,"scratch","-3.00");
    long manual=diff_audio(e,base,scratch);
    assert(manual>100000);
    e->destroy(base);e->destroy(scratch);
    base=e->create(argv[1]);scratch=e->create(argv[1]);
    e->set_param(scratch,"touch","On");e->set_param(scratch,"scratch","-2.00");
    long held=diff_audio(e,base,scratch); assert(held>100000);
    e->destroy(base);e->destroy(scratch);
    void *empty=e->create(argv[2]);assert(empty);
    e->get_param(empty,"status",status,sizeof status);assert(strcmp(status,"No sample")==0);
    int16_t o[256];for(int n=0;n<4;n++){e->render(empty,o,128);for(int i=0;i<256;i++)assert(o[i]==0);}
    e->destroy(empty);
    printf("PASS: SCRATCH STRIP changes audio (%ld); GRAB+velocity changes audio (%ld); empty install silent.\n",manual,held);
    return 0;
}
