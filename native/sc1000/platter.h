/* Geometry-only MPC input adapter. Audio transport remains the SC1000 voice. */
#ifndef VS_PLATTER_H
#define VS_PLATTER_H
#include <math.h>

#define VS_PLATTER_LIFT_RUNNING .090
#define VS_PLATTER_LIFT_STOPPED .38
#define VS_PLATTER_SLIP_TAU .010
#define VS_PLATTER_SLIP_DURATION .070
#define VS_PLATTER_FRAMES 80
#define VS_CARRY_TAU_RUNNING .46
#define VS_CARRY_TAU_STOPPED .62
#define VS_CARRY_STOP_RATE .009
#define VS_CARRY_MAX_TURNS_PER_SEC 6.
#define VS_CARRY_MIN_TURNS_PER_SEC .025
#define VS_CARRY_FULL_SPEED_WINDOW .045
#define VS_CARRY_FADE_WINDOW .085
#define VS_CARRY_INFERRED_WINDOW .100
#define VS_CARRY_INFERRED_MIN_SPEED .45
#define VS_TAU 6.283185307179586476925286766559
#define VS_STROKE_SIZE 12
#define VS_STROKE_WINDOW .070
typedef struct { double at,dt,turn,arc; } VSStrokePoint;
typedef struct {
    double last, angle, turns, anchor;
    double last_motion, flick_rps; /* measured only for release; not input to the held servo */
    VSStrokePoint stroke[VS_STROKE_SIZE];
    double xy_release_rps;
    unsigned stroke_head,stroke_count;
    unsigned same_direction;
    int held, rebase, release, xy;
} VSPlatter;
static inline double vs_platter_idle_limit(int motor){
    return motor?VS_PLATTER_LIFT_RUNNING:VS_PLATTER_LIFT_STOPPED;
}
static inline double vs_turn_wrap(double angle){return angle-floor(angle);}
static inline double vs_limit_rate(double rate,double max_rate){
    return fmax(-max_rate,fmin(max_rate,rate));
}
/* Held speed is measured independently of the release gesture. There is no
 * velocity boost from an old angle/position error. Times are input-local
 * intervals and render-clock ages, never absolute timestamps subtracted
 * across the two clock domains. */
typedef struct {
    double rate, measured_at, dwell;
} VSHandVelocity;
static inline int vs_hand_update(VSHandVelocity*h,double delta,double dt,double audio_now){
    if(fabs(delta)<.00044 || dt<=0.)return 0;
    const double interval=fmax(.004,fmin(.042,dt));
    const double rate=vs_limit_rate(delta/interval,VS_CARRY_MAX_TURNS_PER_SEC);
    if(h->rate*rate<=0. || audio_now-h->measured_at>h->dwell || dt>.070)
        h->rate=rate; /* a genuine direction reversal takes priority */
    else h->rate+=(-expm1(-interval/.009))*(rate-h->rate);
    h->measured_at=audio_now;
    h->dwell=fmax(.008,fmin(.044,interval*1.25));
    return 1;
}
static inline double vs_hand_rate(const VSHandVelocity*h,double audio_now){
    const double decay=fmin(1.,fmax(0.,(audio_now-h->measured_at-h->dwell)/.016));
    return h->rate*(1.-decay);
}
static inline double vs_platter_flick(const VSPlatter *p,double now){
    const double age=now-p->last_motion;
    /* Extend touch lift tolerance without changing the stale MIDI handoff. */
    const double full=p->xy?VS_CARRY_FULL_SPEED_WINDOW:.030;
    const double fade=p->xy?VS_CARRY_FADE_WINDOW:.065;
    const double drive=p->flick_rps*(1.-fmin(1.,fmax(0.,(age-full)/fade)));
    return fabs(drive)>=VS_CARRY_MIN_TURNS_PER_SEC?drive:0.;
}
static inline void vs_platter_clear_stroke(VSPlatter *p){
    p->stroke_head=p->stroke_count=0;
    p->xy_release_rps=0.;
}
/* Record release evidence without putting a dead zone on the held scratch.
 * Only coherent tangential travel can coast, not a stray touch sample. */
static inline void vs_platter_stroke(VSPlatter *p,double delta,double radius,double time,double dt){
    if(fabs(delta)<.0012 || dt<=0.)return;
    const double arc=fabs(delta)*VS_TAU*fmin(.5,radius);
    if(arc<.0025)return;
    p->stroke[p->stroke_head]=(VSStrokePoint){time,fmin(dt,.025),delta,arc};
    p->stroke_head=(p->stroke_head+1)%VS_STROKE_SIZE;
    if(p->stroke_count<VS_STROKE_SIZE)p->stroke_count++;
}
static inline double vs_platter_xy_flick(const VSPlatter *p,double time){
    if(p->stroke_count<2)return 0.;
    const VSStrokePoint newest=p->stroke[(p->stroke_head+VS_STROKE_SIZE-1)%VS_STROKE_SIZE];
    const double age=time-newest.at;
    if(age<0. || age>=.075)return 0.;
    double turns=0.,arc=0.,largest=0.,first=newest.at,before=0.;
    unsigned count=0;
    for(unsigned i=1;i<=p->stroke_count;i++){
        const VSStrokePoint v=p->stroke[(p->stroke_head+VS_STROKE_SIZE-i)%VS_STROKE_SIZE];
        if(newest.at-v.at>VS_STROKE_WINDOW||v.turn*newest.turn<=0.)break;
        turns+=v.turn;arc+=v.arc;largest=fmax(largest,v.arc);count++;
        first=v.at;before=v.dt;
    }
    if(count<2||fabs(turns)<.010||arc<.019||largest>arc*.86)return 0.;
    const double rate=vs_limit_rate(turns/fmax(.012,newest.at-first+before),VS_CARRY_MAX_TURNS_PER_SEC);
    const double drive=rate*(1.-fmax(0.,age-.027)/.048);
    return fabs(drive)>=.10?drive:0.;
}
/* Some hosts send XY motion but no confirmed lift. Only a clear,
 * recent multi-point stroke may carry through the existing idle timeout.
 * A quiet hold or lone XY jump remains on the normal slipmat handoff. */
static inline double vs_platter_idle_flick(const VSPlatter *p){
    if(!p->xy || p->last-p->last_motion>.025)return 0.;
    const double drive=vs_platter_xy_flick(p,p->last);
    return fabs(drive)>=VS_CARRY_INFERRED_MIN_SPEED?drive:0.;
}
static inline void vs_platter_end(VSPlatter *p){
    if(p->held)p->release=1;
    p->held=p->rebase=0;
}
static inline double vs_platter_move(VSPlatter *p,double angle,double head,double now,int explicit_grab,int motor){
    if(!p->held || (!explicit_grab && now-p->last>vs_platter_idle_limit(motor))){
        p->anchor=head;p->turns=0;p->held=1;p->rebase=1;p->release=0;
        p->flick_rps=0.;p->same_direction=0;p->last_motion=now;vs_platter_clear_stroke(p);
    }
    double delta=angle-p->angle;
    if(delta>.5)delta-=1.;
    if(delta<-.5)delta+=1.;
    if(p->rebase)delta=0;
    /* A near-zero move never refreshes momentum. Time-weight a short stroke,
     * but take a deliberate direction reversal immediately. */
    if(fabs(delta)>.00055){
        const double dt=fmax(.004,now-p->last);
        const double rate=vs_limit_rate(delta/dt,VS_CARRY_MAX_TURNS_PER_SEC);
        if(p->flick_rps*rate<=0.||now-p->last_motion>.070){
            p->flick_rps=rate;p->same_direction=1;
        }else{
            if(p->same_direction<2)p->same_direction++;
            const double mix=fmin(1.,dt/.045);
            p->flick_rps+=mix*(rate-p->flick_rps);
        }
        p->last_motion=now;
    }
    p->rebase=0;p->angle=angle;p->last=now;p->turns+=delta;
    return delta;
}
static inline double vs_platter_xy(VSPlatter *p,double x,double y,double head,double now,int explicit_grab,int motor){
    x-=.5;y-=.5;
    /* The UI's both-axes center reset signals lift. A trip near the spindle
     * has no stable angle, so re-anchor the finger angle without rotating. */
    if(fabs(x)<.001 && fabs(y)<.001){
        if(p->held)p->xy_release_rps=vs_platter_xy_flick(p,now);
        vs_platter_end(p);return 0.;
    }
    const double r2=x*x+y*y;
    if(r2<.0121){if(p->held){p->rebase=1;p->last=now;p->flick_rps=0.;p->same_direction=0;vs_platter_clear_stroke(p);}return 0.;}
    if(!p->held && r2>.258)return 0.; /* transparent square corners */
    const double dt=now-p->last;
    const double motion=vs_platter_move(p,vs_turn_wrap(atan2(y,x)/VS_TAU),head,now,explicit_grab,motor);
    vs_platter_stroke(p,motion,sqrt(r2),now,dt);
    return motion;
}
#endif
