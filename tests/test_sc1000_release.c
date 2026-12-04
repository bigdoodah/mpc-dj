/* Measure the lift-to-motor handoff with and without an explicit UI lift.
 * Time is counted in rendered audio frames, not wall-clock or screen FPS. */
#include "engine.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define RATE 48000
#define ONEMS (RATE/1000)
#define TAU 6.2831853071795864769
#define T(q) do{if(!(q)){fprintf(stderr,"Release assertion line %d: %s\n",__LINE__,#q);exit(2);}}while(0)
extern void vs_render_float(void*,float*,int);
extern void vs_set_output_rate(void*,double);
static const mpc_engine_t *api;
static void set(void*d,const char *k,const char *v){api->set_param(d,k,v);}
static double get(void*d,const char*k){char s[48];T(api->get_param(d,k,s,sizeof s)>0);return atof(s);}
static void tick(void*d,int ms){
    float audio[2*ONEMS];
    while(ms--)vs_render_float(d,audio,ONEMS);
}
static void xy(void*d,double angle){
    char b[32];
    snprintf(b,sizeof b,"%.9f",.5+.39*cos(TAU*angle));set(d,"touch_x",b);
    snprintf(b,sizeof b,"%.9f",.5+.39*sin(TAU*angle));set(d,"touch_y",b);
}
static void lift(void*d){
    set(d,"touch_x",".5");
    set(d,"touch_y",".5");
}
static void *deck(const char*folder,int motor){
    void*d=api->create(folder);T(d);
    vs_set_output_rate(d,RATE);
    if(motor)set(d,"deck_play","On");
    tick(d,600);
    return d;
}
static double position_delta(void*d,double origin){return remainder(get(d,"spin_phase")-origin,1.);}
static void steady_grip(void*d){
    const double phase=get(d,"spin_phase");
    for(int i=0;i<65;i++){xy(d,.16);tick(d,10);}
    T(get(d,"debug_grip")==1.);
    T(fabs(position_delta(d,phase))<.0002);
    T(fabs(get(d,"debug_speed"))<.01);
}
static int quarter_speed(void*d,int limit){
    for(int i=1;i<=limit;i++){
        tick(d,1);
        if(get(d,"debug_speed")>=.25)return i;
    }
    return 0;
}
int main(int argc,char**argv){
    T(argc==2||argc==3);
    const int measure_only=argc==3&&!strcmp(argv[2],"--measure-only");
    api=mpc_engine();
    void*d=deck(argv[1],1);
    steady_grip(d);
    double at=get(d,"spin_phase");
    lift(d);
    int speed_at=0, visual_at=0, released=0;
    for(int i=1;i<=140;i++){
        tick(d,1);
        if(!released&&!get(d,"debug_grip"))released=i;
        if(!speed_at&&get(d,"debug_speed")>=.25)speed_at=i;
        if(!visual_at&&position_delta(d,at)>=1./64.)visual_at=i;
    }
    printf("Explicit lift: grip cleared in %d ms, quarter motor speed in %d ms, one platter frame in %d ms\n",released,speed_at,visual_at);
    if(!measure_only){T(released==1);T(speed_at>0&&speed_at<=6);T(visual_at>0&&visual_at<=42);T(get(d,"debug_speed")>.99);}
    api->destroy(d);

    d=deck(argv[1],1);steady_grip(d);at=get(d,"spin_phase");
    const double before=get(d,"debug_head");
    released=speed_at=visual_at=0;
    for(int i=1;i<=520;i++){
        tick(d,1);
        if(!released&&!get(d,"debug_grip"))released=i;
        if(!speed_at&&get(d,"debug_speed")>=.25)speed_at=i;
        if(!visual_at&&position_delta(d,at)>=1./64.)visual_at=i;
    }
    printf("No finger-up from firmware: grip cleared in %d ms, quarter motor speed in %d ms, one platter frame in %d ms\n",released,speed_at,visual_at);
    if(!measure_only){
        T(released>=75&&released<=92);
        T(speed_at>=released&&speed_at-released<=6);
        T(visual_at>=released&&visual_at-released<=42);
        T(get(d,"debug_head")>before);
    }
    api->destroy(d);
    if(measure_only)return 0;

    d=deck(argv[1],1);
    xy(d,.25);tick(d,11);
    for(int i=1;i<=8;i++){xy(d,.25-.008*i);tick(d,5);}
    double back=get(d,"debug_speed");T(back<-.4);
    at=get(d,"spin_phase");lift(d);tick(d,1);
    T(get(d,"debug_speed")<0. && get(d,"debug_carry")==1.);
    T(fabs(position_delta(d,at))<.02);
    tick(d,100);T(get(d,"debug_speed")<0.);
    int return_to_motor=quarter_speed(d,1000);
    T(return_to_motor>0);
    tick(d,1400);T(get(d,"debug_speed")>.96);
    api->destroy(d);

    d=deck(argv[1],1);set(d,"touch","On");xy(d,.24);tick(d,280);
    T(get(d,"debug_grip")==1.);
    set(d,"touch","Off");
    T(quarter_speed(d,6)>0);
    api->destroy(d);

    d=deck(argv[1],0);xy(d,.15);tick(d,10);xy(d,.20);tick(d,30);lift(d);
    tick(d,5000);T(fabs(get(d,"debug_speed"))<.001);
    at=get(d,"spin_phase");tick(d,40);T(fabs(position_delta(d,at))<.0002);
    api->destroy(d);

    d=deck(argv[1],1);set(d,"tempo","240");set(d,"pattern_tap1","On");tick(d,249);
    double pad=get(d,"debug_speed");
    tick(d,2);
    T(fabs(get(d,"debug_speed")-pad)<.30);
    tick(d,55);T(get(d,"debug_speed")>.96);
    api->destroy(d);
    puts("PASS smooth reverse lift, deliberate GRAB hold, stopped deck stays stopped, and pad-to-motor recovery");
    return 0;
}
