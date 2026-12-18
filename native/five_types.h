#pragma once
#include <stdint.h>
/* Project v11 appends performance controls. Audio stays outside the project. */
#define DJ_PTS 2048
typedef struct { float to,db,st; uint32_t back;float attack,release,depth;int reset,color;char name[12]; } Edit;
typedef struct { float pos,gain; } Stroke;
typedef struct {
    Edit edit[8];
    int fav[16],beats[16],sync,slip;
    float momentum,sensitivity;
    int count;
    float length;
    Stroke trace[DJ_PTS];
    struct {int count;float length;Stroke trace[DJ_PTS];} extra[3];
    int rate,grid,span,follow;float swing;
    float speed[16],accel[16],gate[16],len[16];
} Mix;
static inline int mix_valid(const Mix*m){
    if(m->count<0||m->count>DJ_PTS||!(m->length>=0&&m->length<=33)|| (m->count && m->length<.001f))return 0;
    if((unsigned)m->sync>1||(unsigned)m->slip>1||!(m->sensitivity>=0&&m->sensitivity<=1&&m->momentum>=0&&m->momentum<=1))return 0;
    for(int i=0;i<16;i++){
        if(m->fav[i]<1||m->fav[i]>91||m->beats[i]<0||m->beats[i]>93)return 0;
        if(!(m->speed[i]>=.05f&&m->speed[i]<=3&&m->accel[i]>=-1&&m->accel[i]<=1&&m->gate[i]>=0&&m->gate[i]<=1&&m->len[i]>=.05f&&m->len[i]<=1))return 0;
        if(i<8){Edit e=m->edit[i];if(!(e.attack>=0&&e.attack<=100&&e.release>=0&&e.release<=200&&e.depth>=.1f&&e.depth<=3&&(unsigned)e.color<8&&(unsigned)e.reset<=1&&e.name[11]==0))return 0;if(!(e.to>=0&&e.to<=1&&e.db>=-24&&e.db<=12&&e.st>=-12&&e.st<=12&&e.back<=1))return 0;}
    }
    for(int i=0;i<m->count;i++)if(!(m->trace[i].pos>=-2200000&&m->trace[i].pos<=2200000&&m->trace[i].gain>=0&&m->trace[i].gain<=2))return 0;
    if((unsigned)m->follow>1||(unsigned)m->span>3||(unsigned)m->rate>2||(unsigned)m->grid>4||!(m->swing>=0&&m->swing<=66))return 0;
    for(int j=0;j<3;j++){
        if(m->extra[j].count<0||m->extra[j].count>DJ_PTS||!(m->extra[j].length>=0&&m->extra[j].length<=33)||(m->extra[j].count&&m->extra[j].length<.001f))return 0;
        for(int i=0;i<m->extra[j].count;i++){Stroke a=m->extra[j].trace[i];if(!(a.pos>=-2200000&&a.pos<=2200000&&a.gain>=0&&a.gain<=2))return 0;}
    }
    return 1;
}

