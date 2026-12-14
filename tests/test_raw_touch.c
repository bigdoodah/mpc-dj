#include "raw_touch.h"
#include "engine.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#define T(c) do{if(!(c)){fprintf(stderr,"Raw touch line %d: %s\n",__LINE__,#c);exit(2);}}while(0)
#define NEAR(a,b,tol) (fabs((a)-(b))<(tol))
#define TAU 6.2831853071795864769
extern void vs_raw_platter(void*,int,double,double,double);
extern void vs_render_float(void*,float*,int);
extern void vs_set_output_rate(void*,double);
static const mpc_engine_t *api;
static VSRawPoint result;
static int events[VS_RT_REBASE+1];
static void record(void*a,int kind,double x,double y,double t){
    events[kind]++;result=(VSRawPoint){kind,x,y,t};
    if(a)vs_raw_platter(a,kind,x,y,t);
}
static VSRawPoint p;
static int ev(VSRawParser*s,int type,int code,int val,int usec){
    const struct input_event input={.input_event_sec=700,.input_event_usec=usec,.type=type,.code=code,.value=val};
    return vs_rt_parse(s,&input,&p);
}
static int sync(VSRawParser*s,int t){return ev(s,EV_SYN,SYN_REPORT,0,t);}
static void abs_ev(VSRawParser*s,int code,int val){T(!ev(s,EV_ABS,code,val,0));}
static void parser(void){
    VSRawParser s;
    struct input_absinfo x={.minimum=100,.maximum=1100},y={.minimum=10,.maximum=2010};
    vs_rt_init(&s,1,3,90,x,y);
    abs_ev(&s,ABS_MT_SLOT,2);abs_ev(&s,ABS_MT_TRACKING_ID,10);
    abs_ev(&s,ABS_MT_POSITION_X,400);abs_ev(&s,ABS_MT_POSITION_Y,1510);
    T(sync(&s,12000)&&p.kind==VS_RT_DOWN&&NEAR(p.x,.25,1e-8)&&NEAR(p.y,.3,1e-8)&&NEAR(p.t,700.012,1e-8));
    abs_ev(&s,ABS_MT_SLOT,0);abs_ev(&s,ABS_MT_TRACKING_ID,11);
    abs_ev(&s,ABS_MT_POSITION_X,600);abs_ev(&s,ABS_MT_POSITION_Y,910);T(!sync(&s,20000));
    abs_ev(&s,ABS_MT_SLOT,2);abs_ev(&s,ABS_MT_POSITION_X,500);
    T(sync(&s,30000)&&p.kind==VS_RT_MOVE&&NEAR(p.y,.4,1e-8));
    abs_ev(&s,ABS_MT_TRACKING_ID,-1);
    T(sync(&s,40100)&&p.kind==VS_RT_UP&&NEAR(p.t,700.0401,1e-8));
    T(!sync(&s,50000)); /* no handoff to finger 2 */
    abs_ev(&s,ABS_MT_SLOT,0);abs_ev(&s,ABS_MT_TRACKING_ID,-1);T(!sync(&s,52000));
    abs_ev(&s,ABS_MT_TRACKING_ID,12);
    T(sync(&s,55000)&&p.kind==VS_RT_DOWN); /* unchanged slot coordinates still valid */
    T(ev(&s,EV_SYN,SYN_DROPPED,0,60000)&&p.kind==VS_RT_CANCEL);
    T(!sync(&s,65000));
    vs_rt_init(&s,0,1,270,x,y);
    abs_ev(&s,ABS_X,400);abs_ev(&s,ABS_Y,1510);
    T(!ev(&s,EV_KEY,BTN_TOUCH,1,0)&&sync(&s,70000)&&p.kind==VS_RT_DOWN);
    T(NEAR(p.x,.75,1e-8)&&NEAR(p.y,.7,1e-8));
    T(!ev(&s,EV_KEY,BTN_TOUCH,0,0)&&sync(&s,90000)&&p.kind==VS_RT_UP);
}
static VSRawPoint pos(int kind,double t,double x,double y){
    return (VSRawPoint){kind,(294.+(x-.5)*532.)/1280.,(404.+(y-.5)*532.)/800.,t};
}
static void route(void){
    VSRawRoute r={.status=VS_RT_READY};int n=events[VS_RT_DOWN];
    VSRawPoint a=pos(VS_RT_DOWN,70.,.2,.3);
    vs_rt_point(&r,&a,70.,record,NULL);
    T(events[VS_RT_DOWN]==n);
    T(!vs_rt_host(&r,0,.7,70.01,record,NULL));
    T(!vs_rt_host(&r,1,.3,70.012,record,NULL)); /* wrong page/target geometry */
    T(!r.owned);
    T(vs_rt_host(&r,0,.2,70.014,record,NULL));
    T(r.owned && events[VS_RT_DOWN]==n+1 && NEAR(result.x,.2,1e-6)&&NEAR(result.y,.3,1e-6));
    T(vs_rt_host(&r,1,.5,70.017,record,NULL));
    a=pos(VS_RT_UP,70.29,.6,.2);
    vs_rt_point(&r,&a,70.3,record,NULL);
    T(!r.owned&&result.kind==VS_RT_UP&&r.status==VS_RT_USED);
    T(vs_rt_host(&r,0,.5,70.32,record,NULL)); /* host lift echo */
    T(!vs_rt_host(&r,0,.4,70.4,record,NULL));
    T(!vs_rt_host(&r,1,.9,70.405,record,NULL));
    a=pos(VS_RT_DOWN,70.408,.4,.9); /* host pair can arrive first */
    vs_rt_point(&r,&a,70.410,record,NULL);T(r.owned);
    a.kind=VS_RT_CANCEL;vs_rt_point(&r,&a,70.420,record,NULL);
    T(!r.owned&&result.kind==VS_RT_CANCEL&&r.status==VS_RT_READY);
    r=(VSRawRoute){0};
    T(!vs_rt_host(&r,0,.4,80.0,record,NULL)&&!r.mask); /* unavailable => XY */
}
static void tick(void*d,int ms){float b[96];while(ms--)vs_render_float(d,b,48);}
static double get(void*d,const char*k){char b[64];T(api->get_param(d,k,b,sizeof b)>0);return atof(b);}
static void set(void*d,const char*k,const char*v){api->set_param(d,k,v);}
static void *new_deck(const char*path,int motor){
    void*d=api->create(path);T(d);vs_set_output_rate(d,48000);
    if(motor){set(d,"deck_play","On");tick(d,200);}
    set(d,"sample_position",".45");
    return d;
}
static void point(VSRawRoute*r,void*d,int kind,double t,double a){
    VSRawPoint p=pos(kind,t,.5+.4*cos(TAU*a),.5+.4*sin(TAU*a));
    vs_rt_point(r,&p,t,record,d);
    if(kind==VS_RT_DOWN){
        vs_rt_host(r,0,.5+.4*cos(TAU*a),t+.002,record,d);
        vs_rt_host(r,1,.5+.4*sin(TAU*a),t+.003,record,d);
        T(r->owned);
    }
}
static double flick(const char*path,int dir,double dt,int motor){
    void*d=new_deck(path,motor);
    VSRawRoute r={.status=VS_RT_READY};
    const double t=75000.,start=.98;
    point(&r,d,VS_RT_DOWN,t,start);
    const double h=get(d,"debug_head");
    tick(d,700);
    T(get(d,"debug_grip")==1. && get(d,"debug_speed")==0. && h==get(d,"debug_head"));
    /* Same path at different device timestamps, deliberately no audio ticks
       between frames. Host frequency therefore cannot create the result. */
    for(int i=1;i<=7;i++)point(&r,d,VS_RT_MOVE,t+dt*i,start+dir*.014*i);
    double phase=get(d,"spin_phase");
    point(&r,d,VS_RT_UP,t+dt*7+.008,start+dir*.014*7);
    tick(d,7);double speed=get(d,"debug_speed");
    T(speed*dir>0 && get(d,"debug_carry")==1.);
    tick(d,55);
    double travel=remainder(get(d,"spin_phase")-phase,1.)*dir;
    T(travel>0 && fabs(get(d,"debug_speed"))<fabs(speed));
    if(motor){tick(d,3600);T(get(d,"debug_speed")>.98&&get(d,"debug_carry")==0.);}
    else{
        tick(d,4400);T(fabs(get(d,"debug_speed"))<.001);
    }
    printf("raw %s, %g ms samples, speed %+g, coast %.4f turns\n",
        dir>0?"forward":"reverse",dt*1000,speed,travel);
    api->destroy(d);
    return travel;
}
static void hold_and_cancel(const char*path){
    void*d=new_deck(path,0);
    VSRawRoute r={.status=VS_RT_READY};
    point(&r,d,VS_RT_DOWN,4000.,.34);
    point(&r,d,VS_RT_MOVE,4000.012,.38);
    point(&r,d,VS_RT_MOVE,4000.024,.42);
    tick(d,260);
    point(&r,d,VS_RT_UP,4000.284,.42);tick(d,40);
    T(get(d,"debug_carry")==0. && get(d,"debug_grip")==0.);
    point(&r,d,VS_RT_DOWN,4001.,.31);
    point(&r,d,VS_RT_MOVE,4001.014,.33);
    point(&r,d,VS_RT_MOVE,4001.022,.35);
    point(&r,d,VS_RT_UP,4001.030,.35);tick(d,6);
    T(get(d,"debug_carry")==1.);
    point(&r,d,VS_RT_DOWN,4001.1,.35);const double h=get(d,"debug_head");
    tick(d,1);
    T(get(d,"debug_carry")==0. && h==get(d,"debug_head") && get(d,"debug_speed")==0.);
    point(&r,d,VS_RT_MOVE,4001.118,.38);
    VSRawPoint center=pos(VS_RT_MOVE,4001.125,.5,.5);
    vs_rt_point(&r,&center,center.t,record,d);
    double phase=get(d,"spin_phase");
    point(&r,d,VS_RT_MOVE,4001.139,.88);
    T(phase==get(d,"spin_phase")); /* spindle crossing re-anchors */
    point(&r,d,VS_RT_MOVE,4001.149,.86);
    VSRawPoint cancel={.kind=VS_RT_CANCEL,.t=4001.153};
    vs_rt_point(&r,&cancel,cancel.t,record,d);tick(d,15);
    T(get(d,"debug_carry")==0. && get(d,"debug_grip")==0.);
    api->destroy(d);
}
static void route_inverted(void){
    VSRawRoute r={.status=VS_RT_READY,.invert_host_y=-1};
    VSRawPoint p=pos(VS_RT_DOWN,100.,.84,.49);
    vs_rt_point(&r,&p,100.,record,NULL);
    T(!vs_rt_host(&r,0,.84,100.002,record,NULL));
    T(vs_rt_host(&r,1,.51,100.003,record,NULL));
    p=pos(VS_RT_MOVE,100.020,.78,.72);
    vs_rt_point(&r,&p,100.020,record,NULL);
    T(vs_rt_host(&r,1,.28,100.021,record,NULL));
    T(r.learned_y==2 && r.matched_y);
    T(result.y>.70); /* physical down even when the host parameter decreases */
    p=pos(VS_RT_UP,100.025,.78,.72);
    vs_rt_point(&r,&p,100.025,record,NULL);
}
static void ordinary_release(const char*path,int motor,int raw,int scenario){
    void*d=new_deck(path,motor);
    VSRawRoute r={.status=VS_RT_READY};
    const double t=9200.;
    double end=.005;
    const double start=get(d,"spin_phase");
    if(raw){
        point(&r,d,VS_RT_DOWN,t,0);
        if(scenario==2){
            /* A normal short back-and-forth with a tiny last excursion. */
            point(&r,d,VS_RT_MOVE,t+.015,.015);
            point(&r,d,VS_RT_MOVE,t+.025,.030);
            point(&r,d,VS_RT_MOVE,t+.036,.004);
            point(&r,d,VS_RT_MOVE,t+.044,.001);
            end=.001;
        }else if(scenario==1){
            point(&r,d,VS_RT_MOVE,t+.008,.042);
            end=.042;
        }else{
            point(&r,d,VS_RT_MOVE,t+.004,.002);
            point(&r,d,VS_RT_MOVE,t+.009,end);
        }
        tick(d,4);
        const double moved=get(d,"spin_phase");
        if(scenario!=2)T(remainder(moved-start,1.)>0.);
        /* A bad POS report attached to lift is not hand motion. */
        point(&r,d,VS_RT_UP,t+.052,.18);
        T(get(d,"spin_phase")==moved);
    }else{
        for(int i=0;i<3;i++){
            const double a=i==0?0.:(i==1?.002:end);
            char b[64];
            snprintf(b,sizeof b,"%.8f",.5+.4*cos(TAU*a));set(d,"touch_x",b);
            snprintf(b,sizeof b,"%.8f",.5+.4*sin(TAU*a));set(d,"touch_y",b);
            tick(d,4);
        }
        T(remainder(get(d,"spin_phase")-start,1.)>0.);
        set(d,"touch_x",".5");set(d,"touch_y",".5");
    }
    tick(d,1);
    T(get(d,"debug_carry")==0.);
    T(NEAR(get(d,"debug_speed"),motor?1.:0.,.001));
    const double before=get(d,"debug_head");
    tick(d,120);
    if(!motor)T(get(d,"debug_speed")==0. && before==get(d,"debug_head"));
    api->destroy(d);
}
static void physical_direction(const char*path){
    void*d=new_deck(path,0);
    VSRawRoute r={.status=VS_RT_READY};
    const double phase=get(d,"spin_phase"), head=get(d,"debug_head");
    point(&r,d,VS_RT_DOWN,400.,0.); /* starts at 3 o'clock */
    point(&r,d,VS_RT_MOVE,400.012,.025); /* clockwise */
    T(get(d,"spin_phase")==phase&&get(d,"debug_head")==head); /* no jump */
    tick(d,12);
    const double mid=get(d,"spin_phase"), at=get(d,"debug_head");
    T(remainder(mid-phase,1.)>0. && at>head && get(d,"debug_speed")>0.);
    T(NEAR(remainder(mid-phase,1.),(at-head)*(5./9.)/44100.,.00002));
    point(&r,d,VS_RT_MOVE,400.024,.008); /* counterclockwise */
    tick(d,2);
    T(remainder(get(d,"spin_phase")-mid,1.)<0.&&get(d,"debug_head")<at);
    T(get(d,"debug_speed")<0.);
    tick(d,100);
    const double parked=get(d,"debug_head");
    tick(d,60);
    T(get(d,"debug_speed")==0. && get(d,"debug_head")==parked && get(d,"debug_grip"));
    api->destroy(d);
}
static double held_speed(const char*path,int dir,double dt){
    void*d=new_deck(path,0);VSRawRoute r={.status=VS_RT_READY};
    const double t=350.;
    point(&r,d,VS_RT_DOWN,t,.36);
    for(int i=1;i<=4;i++){
        point(&r,d,VS_RT_MOVE,t+dt*i,.36+dir*.010*i);
        tick(d,6);
    }
    const double speed=get(d,"debug_speed");
    T(speed*dir>0. && NEAR(speed,dir*.010/dt/(5./9.),.015));
    api->destroy(d);
    return fabs(speed);
}
static void host_lift_recovery(const char*path){
    void*d=new_deck(path,1);
    VSRawRoute r={.status=VS_RT_READY};
    const double t=2050.;
    point(&r,d,VS_RT_DOWN,t,.12);
    point(&r,d,VS_RT_MOVE,t+.014,.16);
    tick(d,700);
    vs_rt_flush(&r,t+.740,record,d);
    T(r.owned&&get(d,"debug_grip")==1.&&fabs(get(d,"debug_speed"))<.02);
    T(vs_rt_host(&r,0,.5,t+.741,record,d));
    T(vs_rt_host(&r,1,.5,t+.742,record,d));
    vs_rt_flush(&r,t+.763,record,d);T(r.owned);
    point(&r,d,VS_RT_MOVE,t+.766,.18); /* real movement beats the backup lift */
    vs_rt_flush(&r,t+.790,record,d);T(r.owned);
    T(vs_rt_host(&r,0,.62,t+.791,record,d));
    T(vs_rt_host(&r,1,.82,t+.792,record,d));
    T(vs_rt_host(&r,0,.5,t+.811,record,d));
    T(vs_rt_host(&r,1,.5,t+.812,record,d));
    vs_rt_flush(&r,t+.845,record,d);T(!r.owned);
    const double head=get(d,"debug_head");tick(d,1);
    T(!get(d,"debug_grip")&&!get(d,"debug_carry"));
    T(NEAR(get(d,"debug_speed"),1.,.001)&&get(d,"debug_head")>head);
    api->destroy(d);
}
static void normal_play_release(const char*path,int dir,int raw){
    void*d=new_deck(path,1);
    VSRawRoute r={.status=VS_RT_READY};
    const double t=1850.;
    const double start=.06;
    const int k=6;
    for(int j=0;j<=k;j++){
        const double a=start+dir*.004*j;
        if(raw)point(&r,d,j?VS_RT_MOVE:VS_RT_DOWN,t+.014*j,a);
        else{
            char b[40];
            snprintf(b,sizeof b,"%.9f",.5+.4*cos(TAU*a));set(d,"touch_x",b);
            snprintf(b,sizeof b,"%.9f",.5+.4*sin(TAU*a));set(d,"touch_y",b);
        }
        tick(d,14);
    }
    if(raw)point(&r,d,VS_RT_UP,t+.014*k+.012,start+dir*.004*k);
    else{set(d,"touch_x",".5");set(d,"touch_y",".5");}
    tick(d,1);
    T(!get(d,"debug_grip")&&!get(d,"debug_carry")&&NEAR(get(d,"debug_speed"),1.,.001));
    api->destroy(d);
}
static void backspin_resumes(const char*path){
    void*d=new_deck(path,1);
    VSRawRoute r={.status=VS_RT_READY};
    const double t=500.;
    point(&r,d,VS_RT_DOWN,t,.34);
    for(int i=1;i<=6;i++)point(&r,d,VS_RT_MOVE,t+.010*i,.34-.014*i);
    T(vs_rt_host(&r,0,.5,t+.064,record,d));
    T(vs_rt_host(&r,1,.5,t+.065,record,d));
    point(&r,d,VS_RT_UP,t+.067,.34-.014*6); /* native up preserves momentum */
    vs_rt_flush(&r,t+.100,record,d);tick(d,7);
    T(get(d,"debug_carry")==1. && get(d,"debug_speed")<-1.);
    int slow=0,resumed=0;
    for(int i=0;i<1200;i++){
        tick(d,1);
        const double v=get(d,"debug_speed");
        if(fabs(v)<.15)slow++;
        if(v>.99){resumed=1;break;}
    }
    T(resumed && slow<=6 && get(d,"debug_carry")==0);
    api->destroy(d);
}
static void early_move(const char *path){
    void *d=new_deck(path,0);
    VSRawRoute r={.status=VS_RT_READY};
    VSRawPoint a=pos(VS_RT_DOWN,40.,.9,.50), b=pos(VS_RT_MOVE,40.008,.899,.53);
    vs_rt_point(&r,&a,a.t,record,d);
    vs_rt_point(&r,&b,b.t,record,d);
    T(!r.owned);
    vs_rt_host(&r,0,.899,40.009,record,d);
    T(!r.owned);
    T(vs_rt_host(&r,1,.53,40.010,record,d));
    tick(d,1);
    T(get(d,"debug_speed")>0.);
    api->destroy(d);
}
int main(int argc,char**argv){
    T(argc==2);api=mpc_engine();parser();early_move(argv[1]);route();route_inverted();physical_direction(argv[1]);
    for(int dir=-1;dir<=1;dir+=2){
        const double slow=flick(argv[1],dir,.035,0),fast=flick(argv[1],dir,.009,0);
        T(fast>2.5*slow);
    }
    flick(argv[1],-1,.009,1);
    for(int dir=-1;dir<=1;dir+=2){
        const double slow=held_speed(argv[1],dir,.034),fast=held_speed(argv[1],dir,.008);
        T(fast>3.7*slow);
    }
    puts("PASS held PCM and graphics share signed velocity, with no positional repayment");
    hold_and_cancel(argv[1]);
    host_lift_recovery(argv[1]);
    backspin_resumes(argv[1]);
    for(int raw=0;raw<=1;raw++)for(int dir=-1;dir<=1;dir+=2)normal_play_release(argv[1],dir,raw);
    puts("PASS PLAY continuity on weak lifts, missing evdev UP fallback, and true reverse coast");
    for(int m=0;m<=1;m++){
        ordinary_release(argv[1],m,0,0);
        for(int s=0;s<=2;s++)ordinary_release(argv[1],m,1,s);
    }
    puts("PASS physical clockwise/counterclockwise, inverted host Y, nudge/impulse rejection and no motor wind-up");
    puts("PASS raw evdev frames, ownership, fallback, held brake, signed device-time flick, and motor friction");
}
