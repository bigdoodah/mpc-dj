/* Match the original SC1000 Lab manual voice and exercise the MPC platter adapter. */
#include "engine.h"
#include "reference/ScratchCore.h"
#include "../native/sc1000/platter.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define T(q) do{if(!(q)){fprintf(stderr,"SC1000 assertion line %d: %s\n",__LINE__,#q);exit(2);}}while(0)
#define N 256
extern void vs_render_float(void*,float*,int);
extern void vs_set_output_rate(void*,double);
static const mpc_engine_t *api;
static void set(void*d,const char *k,const char *v){api->set_param(d,k,v);}
static double get(void*d,const char*k){char s[48];T(api->get_param(d,k,s,sizeof s)>0);return atof(s);}
static void run(void*d,int blocks){float out[N*2];while(blocks--)vs_render_float(d,out,N);}
static void xy(void*d,double a,double radius){
    char val[32];snprintf(val,sizeof val,"%.9f",.5+radius*cos(a*VS_TAU));set(d,"touch_x",val);
    snprintf(val,sizeof val,"%.9f",.5+radius*sin(a*VS_TAU));set(d,"touch_y",val);
}
static void near(double a,double b,double epsilon){T(fabs(remainder(a-b,1.))<epsilon);}
static void compare_block(void*d,SLCore*c,double *peak,double *err,double *signal){
    float raw[N*2],l[N],r[N];vs_render_float(d,raw,N);sl_render(c,l,r,N);
    for(int i=0;i<N;i++){
        double a=raw[i*2]-l[i], b=raw[i*2+1]-r[i];
        *peak=fmax(*peak,fmax(fabs(a),fabs(b)));*err+=a*a+b*b;*signal+=l[i]*l[i]+r[i]*r[i];
    }
}
int main(int argc,char**argv){
    T(argc==2);api=mpc_engine();void *d=api->create(argv[1]);T(d);
    float a[N*2];vs_render_float(d,a,N);for(int i=0;i<2*N;i++)T(a[i]==0.f);
    /* No initial rotation jump, equal angle at different radii, cross seam,
       hold motionless, reverse a small region, and safe spindle crossing. */
    xy(d,.98,.40);run(d,1);near(get(d,"spin_phase"),0,.0002);
    xy(d,.02,.43);run(d,18);
    double head=get(d,"debug_head"),forward=get(d,"spin_phase");
    T(head>500 && forward>.02);
    T(forward<.15 && fabs(get(d,"debug_speed"))<.001);
    xy(d,.985,.23);run(d,18);
    T(get(d,"debug_head")<head);
    double backward=get(d,"spin_phase");
    T(backward<forward-.02);
    T(fabs(get(d,"debug_speed"))<.001);
    xy(d,.25,.08);run(d,1);xy(d,.41,.28);run(d,1);
    near(get(d,"spin_phase"),backward,.00002);
    set(d,"touch_x",".5");set(d,"touch_y",".5");run(d,1);T(!get(d,"debug_grip"));
    run(d,90);double last=get(d,"spin_phase");
    xy(d,.35,.30);run(d,1);near(get(d,"spin_phase"),last,.0002);
    run(d,70);T(!get(d,"debug_grip")); /* fallback when firmware sends no lift */
    api->destroy(d);

    char path[4096];snprintf(path,sizeof path,"%s/1.wav",argv[1]);
    FILE*f=fopen(path,"rb");T(f);T(!fseek(f,44,SEEK_SET));
    const uint32_t n=44100*3;
    float *l=malloc(n*sizeof(float)),*r=malloc(n*sizeof(float));T(l&&r);
    for(uint32_t i=0;i<n;i++){int16_t z[2];T(fread(z,sizeof z,1,f)==1);l[i]=z[0]/32768.f;r[i]=z[1]/32768.f;}
    fclose(f);
    SLCore*c=sl_create(l,r,n,44100.,44100.);T(c);free(l);free(r);
    d=api->create(argv[1]);T(d);
    double peak=0,err=0,signal=0;
    for(int k=0;k<24;k++)compare_block(d,c,&peak,&err,&signal);
    set(d,"deck_play","On");sl_motor(c,1);
    for(int k=0;k<82;k++)compare_block(d,c,&peak,&err,&signal);
    T(peak<1e-5 && signal>10.);
    /* Matched manual turns with the motor running. MPC angle input is float;
       use its same rounded endpoints for the reference hand positions. */
    const float start=.96f;
    set(d,"platter","0.96");sl_touch_begin(c);
    for(int k=0;k<12;k++)compare_block(d,c,&peak,&err,&signal);
    for(int j=0;j<5;j++){
        const float path[]={.985f,.013f,.034f,.991f,.96f};char b[32];
        snprintf(b,sizeof b,"%.9f",path[j]);set(d,"platter",b);
        double delta=(double)path[j]-start;if(delta<-.5)delta+=1.;
        sl_touch_travel(c,(float)delta);
        for(int k=0;k<12;k++)compare_block(d,c,&peak,&err,&signal);
    }
    /* MPC lift uses its own slipmat handoff, tested separately. The held
       scratch engine and free motor playback still match the iPhone. */
    T(peak<.001 && sqrt(err/signal)<.0002);
    printf("PASS SC1000 Lab voice parity, motor + held push/pull. Peak %.8g, normalized RMS %.8g\n",peak,sqrt(err/signal));
    sl_destroy(c);api->destroy(d);

    /* SC quantum must not be re-planned at a host/MIDI split. */
    void *d1=api->create(argv[1]),*d2=api->create(argv[1]);T(d1&&d2);
    vs_set_output_rate(d1,48000);vs_set_output_rate(d2,48000);
    set(d1,"deck_play","On");set(d2,"deck_play","On");
    float b[N*2];
    for(int k=0;k<160;k++){
        vs_render_float(d1,a,N);
        vs_render_float(d2,b,9);vs_render_float(d2,b+18,127);vs_render_float(d2,b+272,120);
        T(!memcmp(a,b,sizeof a));
    }
    api->destroy(d1);api->destroy(d2);
    puts("PASS radial grasp, stationary hold, direction and seam, spindle handling, timeout, callback partition invariance at 48 kHz.");
    return 0;
}
