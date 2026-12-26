#ifndef MPC_DJ_PRECISION_WAVE_H
#define MPC_DJ_PRECISION_WAVE_H
#include <stdint.h>
#include <stddef.h>
#include <math.h>
/* Exact horizontal display coverage at 1280x628. All legacy musical
 * indices 0..572 remain unchanged. Two signed extrema per column. */
#define VS_PRECISION_DECK 531
#define VS_PRECISION_SAMPLES 883
#define VS_PRECISION_FIRST 573
#define VS_PRECISION_COUNT (2*(VS_PRECISION_DECK+VS_PRECISION_SAMPLES))
#define VS_PRECISION_TOTAL (VS_PRECISION_FIRST+VS_PRECISION_COUNT)
#define VS_WAVE_TOUCH_X VS_PRECISION_TOTAL
#define VS_WAVE_TOUCH_Y (VS_PRECISION_TOTAL+1)
#define VS_WAVE_TOUCH_TOTAL (VS_PRECISION_TOTAL+2)
typedef struct {float low,high;} VSPrecisionPeak;
/* Full decoded PCM, never normalized, smoothed or strided. For stereo,
 * retain the lowest and highest values of either channel in each column.
 * Shorter-than-display buffers repeat an actual sample, never invent one. */
static inline void vs_precision_peaks(const float *pcm,uint32_t frames,VSPrecisionPeak *out,unsigned width){
    for(unsigned i=0;i<width;i++){
        if(!pcm||!frames){out[i]=(VSPrecisionPeak){0,0};continue;}
        uint64_t a=(uint64_t)frames*i/width,b=(uint64_t)frames*(i+1)/width;
        if(b<=a)b=a+1;
        float lo=1.f,hi=-1.f;
        for(uint64_t j=a;j<b;j++)for(unsigned ch=0;ch<2;ch++){
            float x=pcm[2*j+ch];if(!isfinite(x))x=0;
            if(x< -1.f)x=-1.f;
            if(x>1.f)x=1.f;
            if(x<lo)lo=x;
            if(x>hi)hi=x;
        }
        out[i]=(VSPrecisionPeak){lo,hi};
    }
}
#endif
