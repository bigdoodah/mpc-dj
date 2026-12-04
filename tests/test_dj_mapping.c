#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include "../native/dj_mapping.h"
static void msg(DJMap*m,int s,int n,int v,int action,double expected){
 unsigned char raw[]={s,n,v};int found=-1;double out=-9.;
 assert(dj_decode(m,raw,&found,&out)&&found==action&&fabs(out-expected)<1e-9);
}
static void bind(DJMap*m,int a,int ch,int type,int n){
 DJMessage q={ch,type,n,0,128};assert(dj_bind(m,a,&q)==1);
}
int main(int argc,char**argv){
 assert(argc==2);DJMap m;dj_init(&m);
 DJMessage q;assert(!dj_message((unsigned char[]){0xbf,50,1},&q));
 assert(!dj_message((unsigned char[]){0xc1,50,1},&q));
 bind(&m,DJ_JOG,2,DJ_CC,50);DJBinding*b=&m.b[DJ_JOG];
 for(int mode=DJ_TWOS;mode<=DJ_SIGN;mode++){
  b->mode=mode;
  msg(&m,0xb1,50,mode==DJ_OFFSET?65:1,DJ_JOG,1./128);
  msg(&m,0xb1,50,mode==DJ_OFFSET?63:mode==DJ_TWOS?127:65,DJ_JOG,-1./128);
 }
 b->mode=DJ_ABS;
 msg(&m,0xb1,50,127,DJ_JOG,0);
 msg(&m,0xb1,50,0,DJ_JOG,1./128);
 msg(&m,0xb1,50,127,DJ_JOG,-1./128);
 b->mode=DJ_LINEAR;b->invert=1;b->scale=2.;
 msg(&m,0xb1,50,0,DJ_JOG,254./128);
 q=(DJMessage){2,DJ_CC,50,0,128};assert(dj_bind(&m,DJ_FADER,&q)==0);
 bind(&m,DJ_JOG,3,DJ_BEND,0);b->mode=DJ_ABS; b->invert=0;
 msg(&m,0xe2,127,127,DJ_JOG,0);
 msg(&m,0xe2,1,0,DJ_JOG,4./16384);
 bind(&m,DJ_FADER,4,DJ_BEND,0);
 msg(&m,0xe3,0,0,DJ_FADER,0);
 msg(&m,0xe3,127,127,DJ_FADER,1);
 bind(&m,DJ_TOUCH,2,DJ_NOTE,80);
 msg(&m,0x91,80,5,DJ_TOUCH,1);
 assert(b->previous==-1);
 msg(&m,0x91,80,0,DJ_TOUCH,0);
 bind(&m,DJ_CUE,2,DJ_CC,21);
 msg(&m,0xb1,21,64,DJ_CUE,1);
 msg(&m,0xb1,21,127,DJ_CUE,0);
 msg(&m,0xb1,21,0,DJ_CUE,0);
 msg(&m,0xb1,21,64,DJ_CUE,1);
 assert(dj_save(&m,argv[1]));
 DJMap loaded;dj_init(&loaded);assert(dj_load(&loaded,argv[1]));
 assert(loaded.b[DJ_JOG].scale==2.&&loaded.b[DJ_JOG].previous==-1);
 msg(&loaded,0xb1,21,64,DJ_CUE,1);
 msg(&loaded,0xe2,22,5,DJ_JOG,0);
 assert(unlink(argv[1])==0);
 puts("PASS DJ MIDI formats, gates, duplicates, channel 16 isolation and profile round-trip");
}
