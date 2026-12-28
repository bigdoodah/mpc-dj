#pragma once
#include <math.h>
#include <stdint.h>
enum { OVERVIEW_COLS=288, OVERVIEW_BASE=573 };
/* A single pre-rendered frame per column. Upper five bits encode the
   absolute stereo peak; lower three encode mean magnitude / peak.
   Empty spans stay silent. Every source frame participates. */
static inline void overview_scan(const float *pcm,uint32_t frames,float *display,void (*rest)(void)){
    uint32_t budget=88200;
    for(unsigned i=0;i<OVERVIEW_COLS;i++){
        uint32_t a=(uint64_t)i*frames/OVERVIEW_COLS,b=(uint64_t)(i+1)*frames/OVERVIEW_COLS;
        if(a==b&&a<frames)b++;
        double sum=0;float peak=0;
        for(uint32_t j=a;j<b;j++){
            if(rest && !budget){rest();budget=88200;}
            --budget;
            float l=fabsf(pcm[2ull*j]),r=fabsf(pcm[2ull*j+1]);
            if(!isfinite(l))l=0;
            if(!isfinite(r))r=0;
            if(l>peak)peak=l;
            if(r>peak)peak=r;
            sum+=.5*((double)l+r);
        }
        int frame=0;
        if(peak>0){
            int level=peak>=1?31:(int)(peak*31.f+.5f);
            if(!level)level=1;
            int body=(int)(7.*sum/((b-a)*(double)peak)+.5);
            frame=8*level+body;
        }
        display[i]=frame/255.f;
    }
}

static inline void overview_analyze(const float *pcm,uint32_t frames,float *display){
    overview_scan(pcm,frames,display,0);
}
