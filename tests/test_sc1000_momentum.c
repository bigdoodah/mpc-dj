/* Playhead and artwork should coast together. No device access needed. */
#include "engine.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#define T(c) do{if(!(c)){fprintf(stderr,"Momentum L%d: %s\n",__LINE__,#c);exit(2);}}while(0)
#define TAU 6.283185307179586476925
static const mpc_engine_t *a;
extern void vs_render_float(void*,float*,int);
extern void vs_set_output_rate(void*,double);
static void tick(void*d,int ms){float buf[96];while(ms--)vs_render_float(d,buf,48);}
static double get(void*d,const char*k){char b[64];T(a->get_param(d,k,b,sizeof b)>0);return atof(b);}
static void set(void*d,const char*k,const char*v){a->set_param(d,k,v);}
static void xy(void*d,double angle){
    char b[64];
    snprintf(b,sizeof b,"%.9f",.5+.40*cos(TAU*angle));set(d,"touch_x",b);
    snprintf(b,sizeof b,"%.9f",.5+.40*sin(TAU*angle));set(d,"touch_y",b);
}
static void lift(void*d){set(d,"touch_x",".5");set(d,"touch_y",".5");}
static void *deck(const char*path,int play){
    void*d=a->create(path);T(d);vs_set_output_rate(d,48000.);
    if(play){set(d,"deck_play","On");tick(d,190);}
    set(d,"sample_position",".45");
    return d;
}
static void swipe(void*d,double amount){
    xy(d,.35);tick(d,10);
    for(int j=1;j<=8;j++){xy(d,.35+j*amount);tick(d,10);}
}
static double run_flick(const char*path,double amount){
    void*d=deck(path,0);swipe(d,amount);
    const double pre=get(d,"spin_phase");
    lift(d);tick(d,7);
    const double v=get(d,"debug_speed");
    T(get(d,"debug_carry")==1.);
    T(v*amount>0.);
    tick(d,65);
    const double delta=remainder(get(d,"spin_phase")-pre,1.);
    T(delta*amount>0.);
    const double after=get(d,"debug_speed");
    T(fabs(after)<fabs(v)&&after*amount>0.);
    printf("10 ms stroke %+0.4f turns: release %+.2fx, first 72 ms %+.3f turns\n",amount,v,delta);
    tick(d,4300);T(fabs(get(d,"debug_speed"))<.001);T(get(d,"debug_carry")==0.);
    const double still=get(d,"spin_phase");tick(d,100);T(still==get(d,"spin_phase"));
    a->destroy(d);
    return fabs(delta);
}
int main(int argc,char**argv){
    T(argc==2);a=mpc_engine();
    const double slow=run_flick(argv[1],.0022),fast=run_flick(argv[1],.012);
    const double backslow=run_flick(argv[1],-.0022),backfast=run_flick(argv[1],-.012);
    T(fast>2.5*slow&&backfast>2.5*backslow);
    T(fabs(fast-backfast)<.04);
    void*d=deck(argv[1],1);swipe(d,-.014);lift(d);tick(d,7);
    T(get(d,"debug_speed")<-.8 && get(d,"debug_carry")==1.);
    tick(d,170);T(get(d,"debug_speed")<0.);
    tick(d,950);T(get(d,"debug_speed")>0.);
    tick(d,2450);T(get(d,"debug_speed")>.99 && get(d,"debug_carry")==0.);
    a->destroy(d);
    d=deck(argv[1],0);swipe(d,.014);
    for(int k=0;k<15;k++){xy(d,.35+8*.014);tick(d,10);}
    lift(d);tick(d,10);T(get(d,"debug_carry")==0.);
    a->destroy(d);
    d=deck(argv[1],0);swipe(d,-.014);lift(d);tick(d,20);T(get(d,"debug_carry")==1.);
    xy(d,.21);tick(d,2);T(get(d,"debug_grip")==1. && get(d,"debug_carry")==0.);
    a->destroy(d);
    d=deck(argv[1],1);swipe(d,-.014);tick(d,110);
    T(get(d,"debug_grip")==0. && get(d,"debug_carry")==1. && get(d,"debug_speed")<-.9);
    a->destroy(d);
    d=deck(argv[1],0);swipe(d,.014);tick(d,120);
    T(get(d,"debug_grip")==0. && get(d,"debug_carry")==1. && get(d,"debug_speed")>.9);
    a->destroy(d);
    d=deck(argv[1],1);swipe(d,-.014);
    for(int k=0;k<4;k++){xy(d,.35-8*.014);tick(d,10);}
    tick(d,150);
    T(get(d,"debug_grip")==0. && get(d,"debug_carry")==0. && get(d,"debug_speed")>.9);
    a->destroy(d);
    /* Split reset across render calls: never treat half of the reset as
       a hand motion or emit a huge reverse flick. */
    d=deck(argv[1],0);swipe(d,.010);
    const double pre=get(d,"spin_phase");
    set(d,"touch_x",".5");tick(d,4);
    T(fabs(remainder(get(d,"spin_phase")-pre,1.))<.012 && get(d,"debug_grip")==1.);
    set(d,"touch_y",".5");tick(d,10);
    T(get(d,"debug_carry")==1. && get(d,"debug_speed")>.9 && get(d,"debug_speed")<2.2);
    a->destroy(d);
    /* WAV boundary must neither pin the graphic nor swallow travel
       when the player changes direction. */
    for(int side=0;side<=1;side++){
        const double dir=side?1.:-1.;
        d=deck(argv[1],0);set(d,"sample_position",side?"1":"0");
        xy(d,.25);tick(d,10);
        const double origin=get(d,"spin_phase"),head=get(d,"debug_head");
        xy(d,.25+dir*.16);tick(d,10);
        T(remainder(get(d,"spin_phase")-origin,1.)*dir>.02);
        T(fabs(get(d,"debug_head")-head)<.1);
        const double edge=get(d,"spin_phase");
        xy(d,.25+dir*.13);tick(d,15);
        T(remainder(get(d,"spin_phase")-edge,1.)*dir<-.006);
        T((get(d,"debug_head")-head)*dir< -100.);
        a->destroy(d);
    }
    puts("PASS bidirectional flick intensity, brake, motor recovery, stationary lift, regrab, stale fallback");
}
