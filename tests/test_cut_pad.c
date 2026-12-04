#include "engine.h"
#include "../native/vs_project_state.h"
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define T(x) do{if(!(x)){fprintf(stderr,"CUT TEST failed line %d: %s\n",__LINE__,#x);return 2;}}while(0)
static void event(const mpc_engine_t*e,void*d,int status,int n,int velocity){
  uint8_t msg[3]={(uint8_t)status,(uint8_t)n,(uint8_t)velocity};e->midi(d,msg,3);
}
static int matches(const mpc_engine_t*e,void*d,const char*k,const char*v){
  char b[128]={0};return e->get_param(d,k,b,sizeof b)>0&&!strcmp(b,v);
}
static long long magnitude(const mpc_engine_t*e,void*d,int blocks){
  int16_t b[256];long long total=0;
  for(int i=0;i<blocks;i++){e->render(d,b,128);if(i==0)continue;for(int j=0;j<256;j++)total+=abs(b[j]);}
  return total;
}
int main(int argc,char**argv){
 T(argc==2);const mpc_engine_t*e=mpc_engine();void*d=e->create(argv[1]);T(d);
 T(matches(e,d,"cut_pad","Off"));
 /* Physical A14 is Note 49 before MIDI Learn; no scratch cancellation. */
 event(e,d,0x90,24,100);T(matches(e,d,"pattern_ext","Baby"));
 long long normal=magnitude(e,d,24);T(normal>5000);
 event(e,d,0x90,47,100);T(matches(e,d,"cut_pad","On"));
 T(matches(e,d,"pattern_ext","Baby"));
 T(magnitude(e,d,24)==0);
 event(e,d,0x80,47,0);T(matches(e,d,"cut_pad","Off"));
 T(matches(e,d,"pattern_ext","Baby"));T(magnitude(e,d,24)>5000);
 event(e,d,0x90,24,0);T(matches(e,d,"pattern_ext","Baby"));
 e->set_param(d,"pattern_tap0","On");
 /* Cut does not touch the crossfader value, even when its value is changed. */
 e->set_param(d,"fader","83");T(matches(e,d,"fader","83.0"));
 event(e,d,0x90,47,100);T(magnitude(e,d,8)==0);
 event(e,d,0x90,47,0);T(matches(e,d,"cut_pad","Off"));
 T(matches(e,d,"fader","83.0"));
 e->set_param(d,"deck_play","On");T(magnitude(e,d,20)>5000);
 /* CC22 is another gate; touchscreen A14 uses a tap-toggle bool. */
 event(e,d,0xb0,22,127);T(matches(e,d,"cut_pad","On"));
 event(e,d,0xb0,22,0);T(matches(e,d,"cut_pad","Off"));
 e->set_param(d,"cut_pad","On");T(matches(e,d,"cut_pad","On"));
 e->set_param(d,"cut_pad","Off");T(matches(e,d,"cut_pad","Off"));
 /* Held CUT is transient, not a saved-project state. */
 event(e,d,0x90,47,100);vs_project_snapshot snap={0};snap.version=VS_SNAPSHOT_VERSION;
 vs_snapshot_sources(d,&snap);vs_restore_sources(d,&snap);T(matches(e,d,"cut_pad","Off"));
 e->destroy(d);puts("PASS: A14 CUT mutes audio, releases to same fader position, preserves the playing one-shot, CC22, VST parameter, and clears on restore");
 return 0;
}
