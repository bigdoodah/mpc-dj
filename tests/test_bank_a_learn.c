#include "engine.h"
#include "../native/vs_project_state.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define T(x) do{if(!(x)){fprintf(stderr,"LEARN TEST FAIL line %d: %s\n",__LINE__,#x);return 2;}}while(0)
static void note(const mpc_engine_t*e,void*d,int n,int on){uint8_t m[3]={(uint8_t)(on?0x90:0x80),(uint8_t)n,(uint8_t)(on?110:0)};e->midi(d,m,3);}
static int has(const mpc_engine_t*e,void*d,const char*k,const char*v){char b[128]={0};e->get_param(d,k,b,sizeof b);return strcmp(b,v)==0;}
int main(int argc,char**argv){
 T(argc==2);const mpc_engine_t*e=mpc_engine();void*d=e->create(argv[1]);T(d);
 /* Existing default mapping remains functional until a new one is COMPLETE. */
 note(e,d,38,1);T(has(e,d,"pattern_ext","Baby"));note(e,d,38,0);T(has(e,d,"pattern_ext","Baby"));e->set_param(d,"pattern_tap0","On");
 e->set_param(d,"bank_a_learn_start","On");T(has(e,d,"bank_a_status","LEARN: PRESS PAD A01"));
 /* Realistic C major scale degrees, arbitrary octave. Missing chromatic semitones. */
 int nums[16]={60,62,64,65,67,69,71,72,74,76,77,79,81,83,84,86};
 note(e,d,nums[0],1);T(has(e,d,"bank_a_status","LEARN: PRESS PAD A02"));
 T(has(e,d,"bank_a_note01","A01 = 60"));T(has(e,d,"pattern_ext","Manual"));
 note(e,d,60,0);note(e,d,60,1);T(has(e,d,"bank_a_status","DUP NOTE 60 / RETRY A02"));
 e->set_param(d,"bank_a_learn_cancel","On");T(has(e,d,"bank_a_status","BANK A: C0 MAJOR"));
 note(e,d,38,1);T(has(e,d,"pattern_ext","Baby"));note(e,d,38,0);
 e->set_param(d,"bank_a_learn_start","On");
 for(int i=0;i<16;i++){note(e,d,nums[i],1);note(e,d,nums[i],0);}
 T(has(e,d,"bank_a_status","BANK A: LEARNED (16)"));
 for(int i=0;i<16;i++){char key[32],want[32];snprintf(key,sizeof key,"bank_a_note%02d",i+1);snprintf(want,sizeof want,"A%02d = %d",i+1,nums[i]);T(has(e,d,key,want));}
 /* A09 follows the newly learned note; old 38 no longer triggers Baby. */
 note(e,d,74,1);T(has(e,d,"pattern_ext","Baby"));note(e,d,74,0);T(has(e,d,"pattern_ext","Baby"));e->set_param(d,"pattern_tap0","On");
 note(e,d,24,1);T(has(e,d,"pattern_ext","Manual"));note(e,d,24,0);
 note(e,d,81,1);T(has(e,d,"pattern_ext","Flare"));note(e,d,81,0);T(has(e,d,"pattern_ext","Flare"));e->set_param(d,"pattern_tap0","On");
 note(e,d,83,1);T(has(e,d,"pattern_ext","Crab"));/* learned A14 Crab */
 note(e,d,83,0);T(has(e,d,"cut_pad","Off"));
 note(e,d,86,1);T(has(e,d,"pattern_ext","Stab"));note(e,d,86,0);T(has(e,d,"hold_cue","Off"));
 note(e,d,87,1);T(has(e,d,"slot","8"));/* non-Bank-A sample trigger */
 /* Project-chunk path stores the learned mapping, and restored deck uses it. */
 vs_project_snapshot snap={0};snap.version=VS_SNAPSHOT_VERSION;vs_snapshot_sources(d,&snap);
 T(snap.bank_a_custom==1 && snap.bank_a_note[0]==60 && snap.bank_a_note[15]==86);
 void*z=e->create(argv[1]);T(z);vs_restore_sources(z,&snap);
 note(e,z,74,1);T(has(e,z,"pattern_ext","Baby"));note(e,z,74,0);T(has(e,z,"pattern_ext","Baby"));e->set_param(z,"pattern_tap0","On");
 T(has(e,z,"cut_pad","Off"));note(e,z,83,1);T(has(e,z,"pattern_ext","Crab"));note(e,z,83,0);T(has(e,z,"cut_pad","Off"));
 e->set_param(z,"bank_a_reset","On");T(has(e,z,"bank_a_status","BANK A: C0 MAJOR"));
 note(e,z,38,1);T(has(e,z,"pattern_ext","Baby"));note(e,z,38,0);
 e->destroy(z);e->destroy(d);
 puts("PASS Bank A MIDI Learn: 16 Notes-mode pads, duplicate rejection, cancel, one-shot press/release, legacy map, project recall and reset");return 0;
}
