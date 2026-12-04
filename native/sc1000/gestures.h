/* Performance commands, not a second audio engine. Baby, Chirp and Transform
 * use the hand paths and cut windows from the iPhone SC1000 Lab. Other MPC pads
 * keep their established articulations on the same SC1000 playback voice. */
#ifndef VS_SC_GESTURES_H
#define VS_SC_GESTURES_H
typedef struct { double t,x,m; } SCKnot;
typedef struct { SCKnot k[6]; unsigned n, nc; double cuts[5][2]; } SCGesture;
static const SCGesture sc_gestures[13]={
    {{{0,0,.83},{.28,.203,0},{.78,-.169,0},{1,0,.83}},4,0,{{0,0}}},
    {{{0,0,.86},{.43,.235,0},{1,0,.55}},3,1,{{.43,1}}},
    {{{0,0,.87},{.33,.204,0},{.80,-.153,0},{1,0,.87}},4,1,{{.295,.365}}},
    {{{0,0,1.1},{.25,.214,0},{.77,-.166,0},{1,0,1.1}},4,4,{{.101,.149},{.441,.489},{.635,.677},{.875,.917}}},
    {{{0,0,1.1},{.33,.22,0},{.77,-.12,0},{1,0,.84}},4,2,{{.19,.25},{.64,.69}}},
    {{{0,0,1.03},{.33,.24,0},{.80,-.14,0},{1,0,.76}},4,4,{{.095,.128},{.158,.19},{.218,.25},{.276,.31}}},
    {{{0,0,1.1},{.27,.21,0},{.43,.105,-.38},{.74,-.085,0},{1,0,.79}},5,0,{{0,0}}},
    {{{0,0,1.8},{.34,.19,0},{1,0,.73}},3,1,{{.36,1}}},
    {{{0,0,1.4},{.38,.20,0},{.79,-.14,0},{1,0,.72}},4,2,{{0,.39},{.85,1}}},
    {{{0,0,1.03},{.39,.25,0},{.81,-.15,0},{1,0,.92}},4,4,{{.11,.16},{.24,.29},{.52,.57},{.67,.72}}},
    {{{0,0,1.24},{.24,.155,0},{.49,-.03,0},{.73,.12,0},{1,0,-.73}},5,3,{{.18,.28},{.45,.58},{.69,.80}}},
    {{{0,0,1.23},{.32,.22,0},{.66,-.12,0},{1,0,.65}},4,1,{{.87,1}}},
    /* Scribble is generated below: seven short continuous push/pull cycles. */
    {{{0,0,0},{1,0,0}},2,0,{{0,0}}}
};
static inline double sc_gesture(int pattern,double phase,double *slope,float *gate){
    if(pattern==13){
        const double theta=phase*7.*6.2831853071795864769;
        *slope=1.04*sin(theta);
        *gate=phase>.04&&phase<.95;
        return .02364789*(1.-cos(theta));
    }
    const SCGesture *g=&sc_gestures[pattern-1];
    unsigned i=0;while(i+2<g->n&&phase>=g->k[i+1].t)++i;
    const SCKnot a=g->k[i],b=g->k[i+1];
    const double h=b.t-a.t,t=(phase-a.t)/h,u=t*t,v=u*t;
    *slope=6*t*(1-t)*(b.x-a.x)/h+(3*u-4*t+1)*a.m+(3*u-2*t)*b.m;
    *gate=1;
    for(i=0;i<g->nc;i++)if(phase>=g->cuts[i][0]&&phase<g->cuts[i][1])*gate=0;
    return (2*v-3*u+1)*a.x+(v-2*u+t)*h*a.m+(-2*v+3*u)*b.x+(v-u)*h*b.m;
}
#endif
