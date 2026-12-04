#include "engine.h"
#include "../native/vs_project_state.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#define TEST(x) do{if(!(x)){fprintf(stderr,"FAIL %s at line %d\n",#x,__LINE__);return 2;}}while(0)
static double getnumber(const mpc_engine_t*api,void*d,const char*k){char b[120]={0};api->get_param(d,k,b,sizeof b);return atof(b);}
static int status(const mpc_engine_t*api,void*d,const char*k,const char*word){char b[120]={0};api->get_param(d,k,b,sizeof b);return strstr(b,word)!=0;}
static void run(const mpc_engine_t*api,void*d,int n){int16_t b[128*2];while(n>0){int t=n>128?128:n;api->render(d,b,t);n-=t;}}
int main(int argc,char**argv){
 TEST(argc==2);const mpc_engine_t *a=mpc_engine();void*d=a->create(argv[1]);TEST(d);
 TEST(status(a,d,"status","Loaded"));
 /* Set a cue in the current loaded sample, return to it later. */
 a->set_param(d,"deck_play","On");
 run(a,d,1500);double pos=getnumber(a,d,"debug_head");TEST(pos>100);
 a->set_param(d,"set_cue","On");TEST(status(a,d,"cue_info","CUE:SET"));
 run(a,d,2000);a->set_param(d,"reset","On");TEST(fabs(getnumber(a,d,"debug_head")-pos)<5.0);
 /* Press HOLD auditions; releasing returns to precisely that cue position. */
 a->set_param(d,"hold_cue","On");run(a,d,1500);
 TEST(getnumber(a,d,"debug_head")>pos+150);
 a->set_param(d,"hold_cue","Off");TEST(fabs(getnumber(a,d,"debug_head")-pos)<5.0);
 /* HOT STORE arms the next hot pad; later taps jump there. */
 run(a,d,800);double hot=getnumber(a,d,"debug_head");
 a->set_param(d,"hot_store","On");a->set_param(d,"hot_cue1","On");
 TEST(status(a,d,"cue_info","HOT:1"));TEST(status(a,d,"hot_store","Off"));
 run(a,d,750);a->set_param(d,"hot_cue1","On");
 TEST(fabs(getnumber(a,d,"debug_head")-hot)<5.0);
 /* One shot finishes and automatically reverts to Manual, never cycles. */
 a->set_param(d,"tempo","240");a->set_param(d,"pattern","Baby");
 run(a,d,16000);TEST(status(a,d,"pattern","Manual"));
 /* Cue map is captured with per-slot audio references. */
 vs_project_snapshot snap={0};vs_snapshot_sources(d,&snap);
 TEST((snap.cue_bits[0]&3u)==3u);
 TEST(fabs(snap.cue_frames[0][0]-pos)<5.0);
 TEST(fabs(snap.cue_frames[0][1]-hot)<5.0);
 void *e=a->create(argv[1]);TEST(e);vs_restore_sources(e,&snap);
 TEST(status(a,e,"cue_info","CUE:SET"));TEST(status(a,e,"cue_info","HOT:1"));
 a->destroy(e);a->destroy(d);
 puts("PASS hybrid cue, hold-to-play release, hot-cue store/recall, one-shot auto-manual, snapshot cue map");
 return 0;
}
