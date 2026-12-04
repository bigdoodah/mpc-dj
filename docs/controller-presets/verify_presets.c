#define _POSIX_C_SOURCE 200809L
#include "dj_mapping.h"
#include <assert.h>
#include <stdio.h>

static const char *const names[]={"jog","touch","fader","play","stop","cue1","cue2","cue3","cue4","cue"};

static void expect(DJMap*m, int a,int velocity,double min,double max){
 const DJBinding*b=&m->b[a];
 unsigned char msg[]={ (unsigned char)((b->type==DJ_CC?0xb0:0x90)+(b->channel-1)),
                         (unsigned char)b->number, (unsigned char)velocity };
 int decoded=-1;double value=-100;
 assert(dj_decode(m,msg,&decoded,&value)&&decoded==a&&value>=min&&value<=max);
}

int main(int argc,char**argv){
 for(int i=1;i<argc;i++){
  DJMap m;dj_init(&m);assert(dj_load(&m,argv[i]));
  int expected_count=0,fields=0;
  FILE*f=fopen(argv[i],"r");assert(f);
  char line[256],func[24],kind[24],mode[24];int chan,num,inv;double scale;
  while(fgets(line,sizeof line,f)){
   if(line[0]=='#')continue;
   fields=sscanf(line,"%23s %d %23s %d %23s %lf %d",func,&chan,kind,&num,mode,&scale,&inv);
   assert(fields==7);
   int a=-1;for(int j=0;j<DJ_COUNT;j++)if(!strcmp(names[j],func))a=j;
   assert(a>=0);const DJBinding*b=&m.b[a];
   assert(b->enabled&&b->channel==chan&&b->number==num&&b->invert==inv&&b->scale==scale);
   assert(b->type==(!strcmp(kind,"cc")?DJ_CC:DJ_NOTE));
   assert(b->mode==(!strcmp(mode,"twos")?DJ_TWOS:!strcmp(mode,"offset")?DJ_OFFSET:DJ_ABS));
   expected_count++;
  }
  fclose(f);
  assert(expected_count==(strstr(argv[i],"/numark-dj2go2/")?9:10));
  assert(m.b[DJ_JOG].enabled&&m.b[DJ_FADER].enabled);
  expect(&m,DJ_JOG,m.b[DJ_JOG].mode==DJ_OFFSET?65:1,.00001,1.);
  expect(&m,DJ_JOG,m.b[DJ_JOG].mode==DJ_OFFSET?63:127,-1.,-.00001);
  if(m.b[DJ_TOUCH].enabled){expect(&m,DJ_TOUCH,127,1.,1.);expect(&m,DJ_TOUCH,0,0.,0.);}
  expect(&m,DJ_FADER,0,0.,0.);expect(&m,DJ_FADER,127,1.,1.);
  for(int a=DJ_PLAY;a<DJ_COUNT;a++){
   expect(&m,a,127,1.,1.);expect(&m,a,127,0.,0.);
   expect(&m,a,0,0.,0.);expect(&m,a,127,1.,1.);
  }
  double v;int a;const unsigned char seq[]={0xbf,110,127};
  assert(!dj_decode(&m,seq,&a,&v));
 }
 printf("PASS %d controller profiles parsed and exercised\n",argc-1);
}
