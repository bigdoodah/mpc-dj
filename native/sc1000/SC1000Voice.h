/*
 * Adapted from rasteri/SC1000 software/player.c (SC1000 fork of xwax).
 * Copyright (C) 2018 Mark Hills <mark@xwax.org>
 * SC1000 project copyright (C) 2018 Andrew Tait <rasteri@gmail.com>
 * SPDX-License-Identifier: GPL-2.0-only
 * See SC1000-player.c and COPYING for the original source and license.
 *
 * iPhone changes: float PCM, per-instance dither, predecoded stereo,
 * and a fixed internal audio quantum independent of the host callback size.
 */
#ifndef SL_SC1000_VOICE_H
#define SL_SC1000_VOICE_H
#define SC_QUANTUM 256u
typedef struct {
    double motor, rate_to, rate_step, gain_to, gain_step, fader;
    uint32_t rng;
} SCVoice;

/* SC1000's four-point cubic polynomial, adapted to float stereo buffers. */
static double sc_cubic(float y0,float y1,float y2,float y3,double f){
    const double a=y3-y2-y0+y1;
    const double b=y0-y1-a;
    return ((a*f+b)*f+(y2-y0))*f+y1;
}
/* MPC adapter accepts interleaved PCM without copying or converting in render. */
static inline float sc_read_stride(const float *pcm,uint32_t n,double position,unsigned stride){
    const double base=floor(position), f=position-base;
    const int64_t start=(int64_t)base-1;
    float y[4];
    for(int k=0;k<4;k++){
        const int64_t i=start+k;
        y[k]=i>=0&&(uint64_t)i<n?pcm[(size_t)i*stride]:0;
    }
    return (float)sc_cubic(y[0],y[1],y[2],y[3],f);
}
static double sc_dither(SCVoice *s){
    const uint32_t x=s->rng;
    const uint32_t bit=(x^(x>>1)^(x>>21)^(x>>31))&1;
    s->rng=(x<<1)|bit;
    const uint32_t v=(s->rng&0xf)|((s->rng&0xf0000)>>12)|((s->rng&0xf000000)>>16);
    return ((double)v/4096-.5)/32768.;
}
static void sc_plan(SCVoice *s,double rate,double gain,double error_seconds,
                    double motor_rate,int running,int held,double fader,double hz){
    const double samples=SC_QUANTUM*48000./hz;
    if(running)s->motor=motor_rate;
    else s->motor=s->motor>0.1?fmax(0.,s->motor-samples/30000.):0;
    double wanted;
    if(held)wanted=fabs(error_seconds)<.00002?0:40.*error_seconds;
    else{
        const double limited=fmax(-20.,fmin(20.,rate));
        const double slip=samples/200.;
        if(limited<s->motor-.1)wanted=fmin(s->motor,limited+slip);
        else if(limited>s->motor+.1)wanted=fmax(s->motor,limited-slip);
        else wanted=s->motor;
    }
    /* Limit pathological touchscreen jumps and preserve the source's 0.1 at 48 kHz. */
    wanted=fmax(-20.,fmin(20.,wanted));
    const double blend=1.-pow(.9,samples/SC_QUANTUM);
    s->rate_to=rate+blend*(wanted-rate);
    if(wanted==0&&fabs(s->rate_to)<.0001)s->rate_to=0;
    s->rate_step=(s->rate_to-rate)/SC_QUANTUM;
    const double amount=960./samples;
    const double diff=fader-s->fader;
    s->fader+=fmax(-amount,fmin(amount,diff));
    s->gain_to=fmin(1.,fabs(rate)*(.875)*s->fader);
    s->gain_step=(s->gain_to-gain)/SC_QUANTUM;
}
#endif
