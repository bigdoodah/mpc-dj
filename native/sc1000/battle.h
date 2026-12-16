#pragma once
/* Original one-deck scores. Each letter is one beat, each group one
   4/4 bar. End every beat back at the cue, including muted rewinds. */
typedef struct { const char *name,*score; unsigned char beats,swing; } Battle;
#define SCORE(name,swing,seq) {name,seq,sizeof(seq)-1,swing}
static const Battle battle[]={
 SCORE("Orbit to Chirp",13,"uBuT"),
 SCORE("Two Click Bounce",6,"DDuD"),
 SCORE("Crab Swing",18,"wFuw"),
 SCORE("Double Tear",2,"vIvH"),
 SCORE("Tear to Crab Flare",7,"w.wJ" "wvWT"),
 SCORE("Circular Flare",10,"yyuB" "vy.y"),
 SCORE("Vocal Recut",9,"xGxT" "xxuT"),
 SCORE("Delayed Double",14,"QDuQ" "QDwT"),
 SCORE("Orbit Conversation",11,"uD.T" "vuwT" "uD.T" "yywT"),
 SCORE("Pitch Cut Replay",4,"UVWX" "uVUT" "WVUX" "wVuT"),
 SCORE("Backbeat Tears",20,"vDGu" "vwGT" "vDGu" "y.wT"),
 SCORE("Click Ladder",3,"uuuu" "DDDD" "yyyy" "wwDT"),
 SCORE("Funk Recut",15,"xGuT" "xDuT" "xGwT" "xDyy" "x..G" "w..T" "ULWQ" "vwuT"),
 SCORE("Double Time Edit",5,"uDuD" "wvuy" "DDuy" "uDGT" "G.D." "Qyuw" "DDuD" "yywT"),
 SCORE("Break Rebuild",9,"x.xT" "xxGT" "xQuT" "xQwT" "yDGu" "vDGu" "wuyD" "xQ.T"),
 SCORE("Orbit Finale",14,"uBuT" "UJVB" "XQux" "wFJT" "G.G." "vuww" "DDyy" "uQZT"),
 SCORE("Aquaman Pauses",0,"1112"),
 SCORE("Boomerang Flow",0,"2222"),
 SCORE("Inverted Triplets",1,"3323"),
 SCORE("Reverse Reset",0,"4454"),
 SCORE("Closing the Gaps",0,"11.1" "1222"),
 SCORE("Six Note Switch",0,"2233" "2324"),
 SCORE("Scratch Drummer",6,"hihk" "hi4t"),
 SCORE("Triplet Spiral",0,"2523" "3254"),
 SCORE("Reverse Conversation",2,"4.54" "32.4" "4.54" "332t"),
 SCORE("Percussion Exchange",7,"hmhm" "mhmt" "h2mh" "i34t"),
 SCORE("Micro Bursts",1,"s2s3" "4s5t" "d2s3" "s42t"),
 SCORE("Three Against Four",0,"26h2" "6h26" "h26h" "232t"),
 SCORE("Drum Solo",8,"hihk" "hmht" "hmh4" "imkt" "h.h." "mkmi" "2h5i" "34ht"),
 SCORE("Orbiting Triplets",2,"1223" "224t" "5352" "4s3t" "1.1." "2323" "554s" "324t"),
 SCORE("Inversion Relay",0,"2332" "4d25" "5233" "253t" "h.m." "4325" "35s2" "354t"),
 SCORE("Cosmic Dialogue",5,"hihm" "1.12" "2354" "s52t" "h..h" "km4s" "3235" "64.t")
};
#undef SCORE
/* Separate fader masks and stroke destinations on a 24-tick grid.
   Pitch follows needle velocity. Lowercase cells are battle variations. */
#define O 65535
#define Z 0
#define C 0xffc0
#define F 0xf3cf
#define B 0x0fff
#define X 0xcccc
#define R 0xeeee
static const DJStroke cells[128][12]={
 /* Original variations on the techniques illustrated in A-Trak's
    notation, reproduced in F. Miyakawa, Turntablature, fig. 1.
    u: one cut per direction, followed by a muted turnaround.
    v: two forward and two backward pushes, no fader cuts.
    w: one cut spanning two forward pushes, three on the return. */
 ['u']={{6,111,0xfe7f},{6,0,0xfe7f},{6,90,0xfff0},{6,0,0x0fff}},
 ['v']={{6,81,O},{6,182,O},{6,76,O},{6,0,O}},
 ['w']={{6,75,0xfffc},{6,181,0x3fff},{12,0,0xeeef}},
 /* E vocal stab, open-fader three-click pair and two-click orbit. */
 ['x']={{7,159,C},{5,0,Z},{5,127,C},{7,0,Z}},
 ['y']={{12,221,0xeeef},{12,0,0xeeef}},
 /* F triplet studies. The first leaves time between each three strokes.
    The second fills the beat. The third silently prepositions for reverse.
    The fourth divides a reverse pass into three distinct attacks. */
 ['1']={{3,82,C},{3,9,B},{3,96,C},{3,96,Z},{3,12,C},{3,93,B},{3,0,C},{3,0,Z}},
 ['2']={{4,85,0x3fff},{4,11,C},{4,101,B},{4,18,0xfffc},{4,94,B},{4,0,0xfffc}},
 ['3']={{3,127,Z},{3,36,C},{3,116,B},{3,11,C},{3,107,C},{3,30,B},{3,113,C},{3,0,Z}},
 ['4']={{3,206,Z},{5,150,C},{5,89,C},{5,23,C},{3,104,B},{3,0,Z}},
 ['5']={{3,65,C},{5,19,B},{4,124,C},{3,62,C},{5,158,B},{4,0,C}},
 ['6']={{8,161,0xfff0},{8,44,0x0ff0},{5,139,B},{3,0,Z}},
 ['.']={{24,0,Z}},
 ['B']={{12,225,F},{12,0,0xe79e}},
 ['D']={{12,194,0xf3cf},{12,0,0xf3cf}},
 ['F']={{10,206,X},{5,90,B},{4,138,C},{5,0,F}},
 ['G']={{5,96,O},{4,0,Z},{5,0,Z},{6,174,F},{4,0,Z}},
 ['H']={{8,194,C},{8,116,F},{8,0,B}},
 ['I']={{8,95,O},{8,207,C},{8,0,F}},
 ['J']={{5,100,C},{3,39,Z},{4,158,F},{5,62,B},{3,114,C},{4,0,B}},
 ['L']={{15,251,0xccce},{9,0,Z}},
 ['Q']={{4,0,Z},{11,204,0xf39f},{9,0,F}},
 ['T']={{7,186,O},{4,0,Z},{13,0,Z}},
 ['U']={{16,115,O},{8,0,Z}},['V']={{16,145,O},{8,0,Z}},
 ['W']={{16,172,O},{8,0,Z}},['X']={{16,230,O},{8,0,Z}},
 ['Z']={{5,279,Z},{19,0,0xfffc}},
 ['d']={{4,135,O},{2,110,O},{2,149,O},{2,106,O},{2,143,O},{2,102,O},{2,137,O},{2,97,O},{6,0,F}},
 ['h']={{4,92,C},{2,0,Z},{6,0,Z},{4,85,O},{2,0,Z},{6,0,Z}},
 ['i']={{3,130,Z},{5,235,O},{4,0,Z},{3,130,Z},{5,216,X},{4,0,Z}},
 ['k']={{4,85,C},{2,0,Z},{3,100,Z},{3,190,C},{4,115,B},{4,229,X},{4,0,Z}},
 ['m']={{4,133,Z},{4,212,C},{4,0,Z},{5,109,C},{3,0,Z},{4,0,Z}},
 ['s']={{2,53,O},{2,0,O},{2,44,C},{2,0,B},{2,56,O},{2,0,O},{2,41,O},{2,0,Z},{2,52,O},{2,0,O},{2,59,C},{2,0,O}},
 ['t']={{4,111,O},{3,0,Z},{4,112,X},{3,0,Z},{10,0,Z}}
};
#undef O
#undef Z
#undef C
#undef F
#undef B
#undef X
#undef R
static inline double battle_motion(int i,double phase,double*slope,float*gate){
    const Battle*b=battle+i;
    double beat=phase*b->beats;
    unsigned k=(unsigned)beat;
    if(k>=b->beats){*slope=*gate=0;return 0;}
    char key=b->score[k];
    const DJStroke*st=cells[(unsigned char)key];
    /* Repeatable timing offsets, with downbeats locked to the grid.
       Warp time smoothly and apply its derivative to the playback speed. */
    double u=beat-k;
    int jitter=(int)((k*17u+i*7u)%9)-4;
    double swing=(b->swing+jitter)*.01;
    double tick=(u-swing*u*(1.-u))*24.,rate=1.-swing*(1.-2.*u);
    double reach=(key>='U'&&key<='Y')?1.:(1.+.012*jitter);
    double from=0.;
    for(int j=0;j<12&&st[j].ticks;j++){
        double to=st[j].ms*.001*reach;
        if(tick<st[j].ticks){
            double f=tick/st[j].ticks;
            *gate=(st[j].mask&(0x8000u>>(unsigned)(16*f)))?1.f:0.f;
            *slope=(to-from)*6*f*(1.-f)*24*b->beats*rate/st[j].ticks;
            return from+(to-from)*f*f*(3.-2.*f);
        }
        tick-=st[j].ticks;from=to;
    }
    *slope=*gate=0;return 0;
}
