#include "engine.h"
#include "../native/vs_project_state.h"
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#define T(c) do{if(!(c)){fprintf(stderr,"CUT MIDI LEARN FAIL L%d %s\n",__LINE__,#c);return 2;}}while(0)
static void send(const mpc_engine_t*e,void*d,int st,int note,int vel){uint8_t b[3]={(uint8_t)st,(uint8_t)note,(uint8_t)vel};e->midi(d,b,3);}
static int is(const mpc_engine_t*e,void*d,const char*k,const char*v){char b[128]={0};e->get_param(d,k,b,sizeof b);return strcmp(v,b)==0;}
static long long loud(const mpc_engine_t*e,void*d){int16_t b[256];long long v=0;for(int k=0;k<32;k++){e->render(d,b,128);if(k>2)for(int j=0;j<256;j++)v+=abs(b[j]);}return v;}
int main(int argc,char**argv){T(argc==2);
 const mpc_engine_t*e=mpc_engine();void*d=e->create(argv[1]);T(d);
 T(is(e,d,"cut_learn_status","CUT FOLLOWS A14: 47"));
 T(is(e,d,"midi_cut_last","NO MIDI NOTES RECEIVED"));
 send(e,d,0x90,24,110);T(loud(e,d)>10000);
 /* Notes mode sent 83 on A14. Before learning this is not A14. */
 send(e,d,0x90,83,100);T(is(e,d,"cut_pad","Off"));send(e,d,0x80,83,0);e->set_param(d,"slot","1");
 e->set_param(d,"cut_learn_start","On");T(is(e,d,"cut_learn_status","WAITING FOR A14 NOTE ON"));
 send(e,d,0x92,83,100); /* channel 3: one note completes CUT learn */
 T(is(e,d,"cut_learn_status","CUT LEARNED: NOTE 83"));
 T(is(e,d,"midi_cut_last","CH3 NOTE 83 ON V100"));
 T(is(e,d,"cut_pad","Off"));
 send(e,d,0x80,83,0);send(e,d,0x99,83,127); /* any channel */
 T(is(e,d,"cut_pad","On"));T(loud(e,d)==0);
 send(e,d,0x99,83,0); /* velocity-zero Note On is Note Off */
 T(is(e,d,"cut_pad","Off"));T(loud(e,d)>10000);
 /* A14 mapped to 83 should no longer select Bank B slot 4. */
 T(is(e,d,"slot","1"));
 /* CUT binding survives project save and no stuck gate on restore. */
 vs_project_snapshot s={0};s.version=VS_SNAPSHOT_VERSION;
 vs_snapshot_sources(d,&s);T(s.reserved_midi[0]==1 && s.reserved_midi[1]==83);
 void *z=e->create(argv[1]);T(z);vs_restore_sources(z,&s);
 T(is(e,z,"cut_learn_status","CUT LEARNED: NOTE 83"));
 send(e,z,0x90,83,127);T(is(e,z,"cut_pad","On"));
 send(e,z,0x80,83,0);T(is(e,z,"cut_pad","Off"));
 e->set_param(z,"cut_learn_reset","On");
 T(is(e,z,"cut_learn_status","CUT FOLLOWS A14: 47"));
 send(e,z,0x90,83,127);T(is(e,z,"cut_pad","Off"));send(e,z,0x80,83,0);
 send(e,z,0x90,47,127);T(is(e,z,"cut_pad","On"));send(e,z,0x80,47,0);
 /* A full nonchromatic Bank A map can still map A14 without override. */
 e->set_param(z,"bank_a_learn_start","On");
 int notes[16]={60,62,64,65,67,69,71,72,74,76,77,79,81,83,84,86};
 for(int i=0;i<16;i++){send(e,z,0x90,notes[i],100);send(e,z,0x80,notes[i],0);}
 T(is(e,z,"cut_learn_status","CUT FOLLOWS A14: 83"));
 send(e,z,0x90,83,100);T(is(e,z,"cut_pad","On"));send(e,z,0x80,83,0);
 /* Learning another pad's note must be rejected to avoid stealing its pattern. */
 e->set_param(z,"cut_learn_start","On");send(e,z,0x90,60,100);
 T(is(e,z,"cut_learn_status","NOTE 60 USED: TRY A14"));
 send(e,z,0x90,83,100);
 T(is(e,z,"cut_learn_status","CUT LEARNED: NOTE 83"));
 e->set_param(z,"cut_learn_cancel","On");
 e->destroy(z);e->destroy(d);
 puts("PASS dedicated CUT MIDI learn: nonchromatic notes, MIDI channels, velocity-zero release, sound mute, collision, project recall, reset and full map");return 0;
}
