#include "engine.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#define C(x) do{if(!(x)){fprintf(stderr,"FAIL %s line %d\n",#x,__LINE__);return 2;}}while(0)
static double val(const mpc_engine_t*a,void*d,const char*k){char b[128]={0};a->get_param(d,k,b,sizeof b);return atof(b);}
static int txt(const mpc_engine_t*a,void*d,const char*k,const char*v){char b[128]={0};a->get_param(d,k,b,sizeof b);return strcmp(b,v)==0;}
static void play(const mpc_engine_t*a,void*d,int n){int16_t b[128*2];while(n>0){int take=n<128?n:128;a->render(d,b,take);n-=take;}}
static void cc(const mpc_engine_t*a,void*d,int n,int v){uint8_t m[]={0xb0,(uint8_t)n,(uint8_t)v};a->midi(d,m,3);}
static void note(const mpc_engine_t*a,void*d,int op,int n,int v){uint8_t m[]={(uint8_t)op,(uint8_t)n,(uint8_t)v};a->midi(d,m,3);}
int main(int argc,char**argv){C(argc==2);const mpc_engine_t*a=mpc_engine();void*d=a->create(argv[1]);C(d);
  /* CC1 defaults to scratching; CC2 remains fader. */
  C(txt(a,d,"modwheel_mode","Scratch"));
  cc(a,d,1,127);C(val(a,d,"scratch")>3.9);
  a->set_param(d,"modwheel_mode","Crossfader");C(txt(a,d,"modwheel_mode","Crossfader"));
  cc(a,d,1,0);C(val(a,d,"fader")<1.0);C(val(a,d,"scratch")>3.9);
  cc(a,d,1,127);C(val(a,d,"fader")>99.0);
  cc(a,d,2,0);C(val(a,d,"fader")<1.0);cc(a,d,19,0);C(txt(a,d,"modwheel_mode","Scratch"));
  a->set_param(d,"tempo","240");
  a->set_param(d,"pattern_hold8","On");C(txt(a,d,"pattern_ext","Stab"));
  play(a,d,1000);a->set_param(d,"pattern_hold8","Off");C(txt(a,d,"pattern_ext","Stab"));
  play(a,d,12000);C(txt(a,d,"pattern_ext","Manual"));
  a->set_param(d,"pattern_hold10","On");C(txt(a,d,"pattern_ext","2Click Flare"));
  play(a,d,90000);C(txt(a,d,"pattern_ext","Manual"));C(txt(a,d,"pattern_hold10","On"));
  a->set_param(d,"pattern_hold10","On");C(txt(a,d,"pattern_ext","Manual")); /* no new edge */
  a->set_param(d,"pattern_hold10","Off");
  note(a,d,0x90,76,120);C(txt(a,d,"pattern_ext","Scribble"));
  note(a,d,0x80,76,0);C(txt(a,d,"pattern_ext","Scribble"));
  note(a,d,0x90,64,120);C(txt(a,d,"pattern_ext","Baby"));
  play(a,d,1800);C(val(a,d,"debug_phase")>.1);
  note(a,d,0x90,64,0);C(txt(a,d,"pattern_ext","Baby"));
  note(a,d,0x90,64,120);C(val(a,d,"debug_phase")==0.);
  /* CC20 starts exactly once at each rising edge. */
  cc(a,d,21,127);cc(a,d,20,127);C(txt(a,d,"pattern_ext","Scribble"));
  play(a,d,13000);C(txt(a,d,"pattern_ext","Manual"));
  cc(a,d,20,96);C(txt(a,d,"pattern_ext","Manual"));
  cc(a,d,20,0);cc(a,d,20,127);cc(a,d,20,0);C(txt(a,d,"pattern_ext","Scribble"));
  /* Extended pattern selection itself is compatible with automation. */
  a->set_param(d,"pattern_ext","Boomerang");C(txt(a,d,"pattern_ext","Boomerang"));
  play(a,d,16000);C(txt(a,d,"pattern_ext","Manual"));
  a->destroy(d);puts("PASS: one-shot note and CC triggers, retrigger, legacy automation, mod wheel");return 0;
}
