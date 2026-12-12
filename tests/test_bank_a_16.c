#include "engine.h"
#include "../native/vs_project_state.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"Bank A FAIL: %s line %d\n",#x,__LINE__);return 2;}}while(0)
static void note(const mpc_engine_t *e, void*d,int kind,int n,int velocity){
    uint8_t m[]={ (uint8_t)kind,(uint8_t)n,(uint8_t)velocity};e->midi(d,m,3);
}
static int is(const mpc_engine_t*e,void*d,const char*key,const char*expect){
    char buf[128]={0};e->get_param(d,key,buf,sizeof(buf));return strcmp(buf,expect)==0;
}
static void play(const mpc_engine_t*e,void*d,int n){int16_t b[256];while(n>0){int f=n<128?n:128;e->render(d,b,f);n-=f;}}
int main(int argc,char**argv){
    CHECK(argc==2);
    const mpc_engine_t*e=mpc_engine();void*d=e->create(argv[1]);CHECK(d);
    const char*patterns[]={"Baby","Forward","Chirp","Transform","Flare","Crab","Tear",
         "Stab","Reverse Stab","2Click Flare","Orbit","Boomerang","Scribble"};
    const int expected[]={24,26,28,29,31,33,35,36,38,40,41,43,45,47,48,50};
    CHECK(is(e,d,"bank_a_status","BANK A: C0 MAJOR"));
    for(int i=0;i<16;i++){
        char key[32], label[32];
        snprintf(key,sizeof key,"bank_a_note%d",i+1);
        snprintf(label,sizeof label,"A%02d = %d",i+1,expected[i]);
        CHECK(is(e,d,key,label));
    }
    note(e,d,0x90,37,100);CHECK(is(e,d,"pattern_ext","Manual"));

    double pos[8];char b[128],key[32];
    e->set_param(d,"deck_play","On");
    for(int i=0;i<8;i++){
        play(e,d,1300);
        e->get_param(d,"debug_head",b,sizeof b);pos[i]=atof(b);
        CHECK(pos[i]>(i?pos[i-1]:0));
        e->set_param(d,"hot_store","On");
        note(e,d,0x90,expected[i],100);note(e,d,0x80,expected[i],0);
        CHECK(is(e,d,"hot_store","Off"));
    }
    vs_project_snapshot snap={0};snap.version=VS_SNAPSHOT_VERSION;
    vs_snapshot_sources(d,&snap);CHECK((snap.cue_bits[0]&510)==510);
    e->destroy(d);d=e->create(argv[1]);CHECK(d);vs_restore_sources(d,&snap);
    for(int i=0;i<8;i++){
        snprintf(key,sizeof key,"hot_cue%d",i+1);
        e->set_param(d,key,"On");
        e->get_param(d,"debug_head",b,sizeof b);CHECK(fabs(atof(b)-pos[i])<2);
        note(e,d,0x90,expected[8],100);play(e,d,1);
        e->get_param(d,"debug_head",b,sizeof b);CHECK(fabs(atof(b)-pos[i])<2);
        if(i==4){
            note(e,d,0x90,45,100);CHECK(is(e,d,"cut_pad","On"));
            CHECK(is(e,d,"pattern_ext","Baby"));
            note(e,d,0x80,45,0);CHECK(is(e,d,"cut_pad","Off"));
        }
        note(e,d,0x90,i==4?52:expected[8+i],100);note(e,d,0x80,expected[8+i],0);
        CHECK(is(e,d,"pattern_ext",patterns[i]));
        play(e,d,60000);CHECK(is(e,d,"pattern_ext","Manual"));
        note(e,d,0x90,i==0?88:i==2?89:i<4?60+i:88+i,100);
        e->get_param(d,"debug_head",b,sizeof b);CHECK(fabs(atof(b)-pos[i])<2);
    }
    note(e,d,0x90,87,100);CHECK(is(e,d,"slot","8"));
    e->destroy(d);
    puts("PASS eight cue positions, snapshot restore, scratch origins, eight one-shots and MIDI aliases");
    return 0;
}
