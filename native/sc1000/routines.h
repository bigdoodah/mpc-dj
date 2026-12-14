#pragma once
/* A beat is 24 ticks. Each stroke ends at the indicated millisecond
 * offset from the selected cue. Mask bits open the fader from MSB to LSB.
 * Split strokes at zero velocity to make tears without jumping the audio. */
typedef struct { unsigned char ticks; unsigned short ms,mask; } DJStroke;
static const DJStroke moves[][10]={
#define O 0xffff
#define F 0xf9ff
#define X 0xe79f
#define R 0xcccc
#define H 0xfff0
#define T 0xeeee
#define Z 0
 {{12,215,H},{12,0,0x0fff}}, // 0 chirp
 {{6,130,O},{6,0,Z},{6,172,O},{6,0,Z}}, // 1 doubles
 {{8,174,Z},{8,85,O},{8,0,F}}, // 2 pull
 {{6,125,H},{6,0,0x0fff},{4,92,H},{4,0,O},{4,0,Z}}, // 3 swung chirps
 {{8,198,O},{5,100,O},{3,100,Z},{8,0,O}}, // 4 tear
 {{12,241,X},{12,0,R}}, // 5 crab return
 {{8,148,T},{8,13,F},{8,0,Z}}, // 6 space
 {{4,80,O},{4,0,H},{4,116,O},{4,0,H},{4,145,O},{4,0,H}}, // 7 ascending triplets
 {{9,179,F},{3,91,H},{6,201,X},{6,0,F}}, // 8 swing orbit
 {{3,73,O},{3,0,Z},{3,79,O},{3,0,Z},{6,169,T},{6,0,X}}, // 9 stutter
 {{6,138,X},{6,0,F},{6,124,F},{6,0,X}}, // 10 mirror
 {{4,99,Z},{4,0,O},{8,171,R},{8,0,O}}, // 11 reverse crab
 {{3,53,H},{3,0,O},{3,56,H},{3,0,O},{3,63,H},{3,0,O},{3,65,H},{3,0,O}}, // 12 scribble
 {{5,106,F},{3,49,H},{4,138,F},{5,34,X},{3,89,O},{4,0,H}}, // 13 weave
 {{15,290,0xf39c},{9,0,0x67ef}}, // 14 long drag
 {{4,119,O},{4,0,Z},{4,0,Z},{4,124,H},{4,0,Z},{4,0,Z}}, // 15 stop time
 {{8,175,X},{4,104,F},{4,198,H},{8,0,R}}, // 16 flare ladder
 {{4,72,H},{4,0,O},{4,85,F},{4,0,F},{4,110,X},{4,0,X}}, // 17 accelerating cuts
 {{3,78,O},{3,0,O},{6,132,X},{4,64,H},{4,144,F},{4,0,H}}, // 18
 {{6,162,Z},{4,70,F},{4,139,F},{4,45,X},{6,0,O}}, // 19
 {{3,60,O},{3,0,O},{3,56,O},{3,0,O},{4,90,R},{4,0,H},{4,0,Z}}, // 20
 {{5,133,H},{3,0,Z},{5,113,O},{3,0,Z},{5,94,H},{3,0,Z}}, // 21
 {{4,91,F},{3,45,H},{3,109,X},{4,29,F},{3,90,H},{3,25,X},{2,66,O},{2,0,H}}, // 22
 {{6,116,O},{6,0,Z},{3,75,O},{3,0,Z},{3,56,O},{3,0,Z}}, // 23
 {{12,220,0xf0fc},{6,74,F},{6,0,Z}}, // 24
 {{6,171,X},{3,115,H},{3,161,O},{6,22,T},{3,102,O},{3,0,F}}, // 25
 {{3,90,Z},{3,0,H},{3,97,Z},{3,0,H},{4,123,F},{4,0,X},{4,0,Z}}, // 26
 {{6,125,R},{6,0,R},{4,90,H},{4,0,Z},{4,0,Z}}, // 27
 {{5,110,O},{5,0,F},{5,124,X},{5,0,T},{2,53,H},{2,0,O}}, // 28
 {{4,91,X},{4,0,F},{3,68,F},{3,0,H},{3,57,O},{3,0,H},{2,51,O},{2,0,O}}, // 29
 {{3,78,O},{3,0,Z},{3,75,H},{3,0,O},{6,194,O},{6,0,0xfc00}}, // 30
 {{5,145,H},{3,0,Z},{3,73,O},{3,0,Z},{4,139,O},{6,0,Z}} // 31
#undef O
#undef F
#undef X
#undef R
#undef H
#undef T
#undef Z
};
typedef struct {unsigned char beats,move[8];} DJRoutine;
static const DJRoutine routines[32]={
 {1,{1}},{1,{2}},{1,{3}},{1,{4}},
 {1,{5}},{1,{7}},{1,{8}},{1,{9}},
 {2,{0,10}},{2,{11,6}},{2,{12,14}},{2,{13,15}},
 {2,{21,23}},{2,{16,17}},{2,{19,24}},{2,{18,30}},
 {4,{13,16,22,31}},{4,{7,10,17,27}},{4,{12,19,20,14}},{4,{11,25,9,26}},
 {4,{28,8,28,29}},{4,{23,13,22,30}},{4,{17,5,18,27}},{4,{16,26,25,31}},
 {4,{29,22,12,15}},{4,{18,20,13,25}},{4,{14,7,9,22}},{4,{10,19,28,30}},
 {8,{15,9,15,22,20,14,25,31}},{8,{21,17,12,29,23,13,18,27}},
 {8,{19,26,11,25,28,22,29,30}},{8,{9,13,17,25,12,28,22,31}}
};
static inline double dj_routine(int i,double phase,double *slope,float *gate){
    const DJRoutine*r=&routines[i];
    double at=phase*r->beats;
    int bar=(int)at;
    if(bar>=r->beats){*gate=0;*slope=0;return 0;}
    double tick=(at-bar)*24.,from=0.;
    const DJStroke*m=moves[r->move[bar]];
    for(int j=0;j<10&&m[j].ticks;j++){
        const double to=.001*m[j].ms;
        if(tick<m[j].ticks){
            double u=tick/m[j].ticks;
            unsigned bit=(unsigned)(u*16.);
            *gate=(m[j].mask&(0x8000u>>bit))?1.f:0.f;
            *slope=(to-from)*6.*u*(1.-u)*24.*r->beats/m[j].ticks;
            return from+(to-from)*u*u*(3.-2.*u);
        }
        from=to;tick-=m[j].ticks;
    }
    *gate=0;*slope=0;return 0;
}
