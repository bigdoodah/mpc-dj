#include "engine.h"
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
    for(int i=0;i<13;i++){
        int n=expected[i];
        note(e,d,0x90,n,100);
        CHECK(is(e,d,"pattern_ext",patterns[i]));
        CHECK(is(e,d,"slot","1")); /* A bank never selects a sample slot. */
        play(e,d,44100); /* a held pad still returns to Manual */
        CHECK(is(e,d,"pattern_ext","Manual"));
        note(e,d,0x80,n,0);
        CHECK(is(e,d,"pattern_ext","Manual"));
        note(e,d,0x90,n,100);
        note(e,d,0x90,n,0); /* Release does not interrupt the scratch. */
        CHECK(is(e,d,"pattern_ext",patterns[i]));
    }
    note(e,d,0x90,24,100);CHECK(is(e,d,"pattern_ext","Baby"));
    note(e,d,0x90,47,100);CHECK(is(e,d,"cut_pad","On")); /* A14 CUT */
    CHECK(is(e,d,"pattern_ext","Baby")); /* Cut never cancels the scratch */
    note(e,d,0x80,47,0);CHECK(is(e,d,"cut_pad","Off"));
    note(e,d,0x80,24,0);
    play(e,d,1024);
    CHECK(!is(e,d,"debug_head","0.000"));
    note(e,d,0x90,48,100); /* A15 CUE */
    CHECK(is(e,d,"pattern_ext","Manual"));
    CHECK(is(e,d,"debug_head","0.000"));
    note(e,d,0x90,50,100);CHECK(is(e,d,"hold_cue","On")); /* A16 */
    note(e,d,0x80,50,0);CHECK(is(e,d,"hold_cue","Off"));
    note(e,d,0x90,50,100);CHECK(is(e,d,"hold_cue","On"));
    note(e,d,0x90,50,0);CHECK(is(e,d,"hold_cue","Off"));
    note(e,d,0x90,80,100);CHECK(is(e,d,"slot","1"));
    note(e,d,0x90,87,100);CHECK(is(e,d,"slot","8")); /* sample slots moved outside Bank A */
    note(e,d,0x90,24,100);CHECK(is(e,d,"slot","8"));CHECK(is(e,d,"pattern_ext","Baby"));
    note(e,d,0x80,24,0);CHECK(is(e,d,"pattern_ext","Baby"));
    note(e,d,0x90,64,100);CHECK(is(e,d,"pattern_ext","Baby")); /* old pattern keyboard alias */
    note(e,d,0x80,64,0);CHECK(is(e,d,"pattern_ext","Baby"));
    e->destroy(d);
    puts("PASS: Bank A A01-A16 Key 37 G2 Notes/C0 major, 13 one-shot scratches, CUT / CUE / HOLD CUE, and no slot collision");
    return 0;
}
