#define _POSIX_C_SOURCE 200809L
#include "engine.h"
#include "../native/vs_project_state.h"
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <sys/stat.h>

static void cc(const mpc_engine_t *e,void*d,int key,int val){uint8_t m[]={0xb0,(uint8_t)key,(uint8_t)val};e->midi(d,m,3);}
static void note(const mpc_engine_t *e,void*d,int key){uint8_t m[]={0x90,(uint8_t)key,100};e->midi(d,m,3);}
static void check(const mpc_engine_t *e,void*d,const char*k,const char*want){char got[256]={0};assert(e->get_param(d,k,got,sizeof got));if(strcmp(got,want)){fprintf(stderr,"%s: %s != %s\n",k,got,want);exit(2);}}
static int wait_for(const mpc_engine_t *e,void*d,const char*k,const char*fragment){
    char got[256]={0};
    for(int i=0;i<150;i++){
        int16_t tmp[256]; e->render(d,tmp,128);
        e->get_param(d,k,got,sizeof got);
        if(strstr(got,fragment))return 1;
        struct timespec ts={0,20000000};nanosleep(&ts,NULL);
    }
    fprintf(stderr,"Timed out waiting for %s contains %s (got %s)\n",k,fragment,got);
    return 0;
}
static double energy(const mpc_engine_t *e,void*d){int16_t buf[1024];double total=0;for(int k=0;k<14;k++){e->render(d,buf,512);for(int i=0;i<1024;i++)total+=abs(buf[i]);}return total;}
int main(int argc,char **argv){
    assert(argc==3);
    assert(setenv("VS_BANK_ROOT",argv[2],1)==0);
    const mpc_engine_t *e=mpc_engine();
    void *d=e->create(argv[1]);assert(d);
    note(e,d,24);check(e,d,"pattern_ext","Baby");check(e,d,"slot","1");
    note(e,d,45);check(e,d,"pattern_ext","Scribble");check(e,d,"slot","1");
    note(e,d,80);check(e,d,"slot","1");
    note(e,d,81);check(e,d,"slot","2");
    note(e,d,80);check(e,d,"slot","1");
    note(e,d,100);check(e,d,"slot","1"); /* unmapped note ignored */
    note(e,d,47);check(e,d,"cut_pad","On");check(e,d,"pattern_ext","Scribble");
    {uint8_t off[3]={0x80,47,0};e->midi(d,off,3);}
    check(e,d,"cut_pad","Off");
    cc(e,d,4,127);check(e,d,"pattern","Tear");
    cc(e,d,4,0);check(e,d,"pattern","Manual");
    cc(e,d,5,127);check(e,d,"rpm","78");
    cc(e,d,6,0);check(e,d,"motor","Off");
    cc(e,d,6,127);check(e,d,"motor","On");
    cc(e,d,2,0);check(e,d,"fader","0.0");energy(e,d);assert(energy(e,d)<1);
    cc(e,d,2,127);assert(energy(e,d)>10000);
    cc(e,d,3,127);check(e,d,"touch","On");
    cc(e,d,1,0);check(e,d,"scratch","-4.00");
    cc(e,d,3,0);check(e,d,"touch","Off");
    cc(e,d,7,127); /* cue */
    cc(e,d,8,64);
    cc(e,d,9,127);check(e,d,"hamster","On");
    cc(e,d,10,127);check(e,d,"curve","Smooth");
    cc(e,d,11,127);check(e,d,"pitch_range","16");
    cc(e,d,9,0);cc(e,d,10,0);
    e->set_param(d,"bank_number","4");e->set_param(d,"bank_save","On");
    assert(wait_for(e,d,"bank_status","Packed Bank 04"));
    vs_project_snapshot ss={0};vs_snapshot_sources(d,&ss);
    assert(ss.bank==4 && strstr(ss.paths[0],"1.wav") && strstr(ss.paths[1],"2.wav"));
    char bankfile[4096];snprintf(bankfile,sizeof bankfile,"%s/Bank04/slot01.wav",argv[2]);
    assert(access(bankfile,R_OK)==0);
    e->destroy(d);
    /* Restore with original files deleted: the packed bank supplies fallback. */
    char path[4096];snprintf(path,sizeof path,"%s/1.wav",argv[1]);assert(unlink(path)==0);
    snprintf(path,sizeof path,"%s/2.wav",argv[1]);assert(unlink(path)==0);
    d=e->create(argv[1]);assert(d);
    vs_restore_sources(d,&ss);
    assert(wait_for(e,d,"loaded_name","slot01.wav"));
    check(e,d,"slot","1");
    e->set_param(d,"deck_play","On");
    assert(energy(e,d)>10000);
    e->set_param(d,"bank_number","4");e->set_param(d,"bank_load","On");
    assert(wait_for(e,d,"bank_status","Bank 04: 2 loaded, 0 failed"));
    e->destroy(d);
    puts("PASS: MIDI pad notes + CC controls, packed bank, missing-source project restore and bank load.");
}
