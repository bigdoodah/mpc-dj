/* External DJ controller mapping, derived from the v1.1 prototype; GPL-2.0-only. */
#ifndef VS_DJ_MAPPING_H
#define VS_DJ_MAPPING_H
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

enum {DJ_JOG,DJ_TOUCH,DJ_FADER,DJ_PLAY,DJ_STOP,DJ_CUE1,DJ_CUE2,DJ_CUE3,DJ_CUE4,DJ_CUE,DJ_CUE5,DJ_CUE6,DJ_CUE7,DJ_CUE8,DJ_FX_FIRST,DJ_COUNT=DJ_FX_FIRST+8};
enum {DJ_CC,DJ_NOTE,DJ_BEND};
enum {DJ_ABS,DJ_TWOS,DJ_OFFSET,DJ_SIGN,DJ_LINEAR,DJ_MODES};
enum {DJ_PROFILES=4};
typedef struct {int enabled,channel,type,number,mode,invert,previous,down; double scale;} DJBinding;
typedef struct {DJBinding b[DJ_COUNT];} DJMap;
typedef struct {int channel,type,number,value,range;} DJMessage;
static const char *const dj_names[]={"jog","touch","fader","play","stop","cue1","cue2","cue3","cue4","cue","cue5","cue6","cue7","cue8","echo","lowpass","highpass","brake","backspin","repeat","tape","wear"};
static const char *const dj_types[]={"cc","note","bend"};
static const char *const dj_modes[]={"abs","twos","offset","sign","linear"};

static inline void dj_reset(DJMap*m){
 for(int i=0;i<DJ_COUNT;i++){m->b[i].previous=-1;m->b[i].down=0;}
}
static inline void dj_init(DJMap*m){
 *m=(DJMap){0};for(int i=0;i<DJ_COUNT;i++)m->b[i].scale=1.;
 dj_reset(m);
}
static inline int dj_message(const unsigned char*m,DJMessage*q){
 int kind=m[0]&240,ch=(m[0]&15)+1,n=m[1]&127,v=m[2]&127;
 int t=kind==176?DJ_CC:(kind==128||kind==144)?DJ_NOTE:kind==224?DJ_BEND:-1;
 /* Numark sends the physical crossfader as BF 08. Only an explicit
  * crossfader mapping can claim it; Scratch Capture uses CC 102–117. */
 if(t<0||(ch==16&&(t!=DJ_CC||n!=8)))return 0;
 int range=128;
 if(t==DJ_BEND){v=n+128*v;n=0;range=16384;}
 if(kind==128)v=0;
 *q=(DJMessage){ch,t,n,v,range};return 1;
}
static inline int dj_down(const DJMessage*q){
 return q->type==DJ_NOTE?q->value>0:q->value>=q->range/2;
}
static inline int dj_kind_allowed(int action,int type){
 return action==DJ_JOG||action==DJ_FADER?type!=DJ_NOTE:
        type!=DJ_BEND;
}
static inline int dj_match(const DJBinding*b,const DJMessage*q){
 return b->enabled&&b->channel==q->channel&&b->type==q->type&&b->number==q->number;
}
/* Collect only NOTE addresses. CC and Pitch Bend with the same number are
 * distinct MIDI message types and must not block a note-strip range. */
static inline void dj_note_addresses(const DJMap*m,uint16_t notes[128]){
 for(int i=0;i<DJ_COUNT;i++){
  const DJBinding*b=&m->b[i];
  if(b->enabled&&b->type==DJ_NOTE&&b->channel>=1&&b->channel<=16&&b->number>=0&&b->number<128)
   notes[b->number]|=(uint16_t)(1u<<(b->channel-1));
 }
}
/* One MIDI address per action, one action per MIDI address. */
static inline int dj_bind(DJMap*m,int a,const DJMessage*q){
 if(!dj_kind_allowed(a,q->type)||(q->channel==16&&(a!=DJ_FADER||q->type!=DJ_CC||q->number!=8)))return -1;
 for(int i=0;i<DJ_COUNT;i++)if(i!=a&&dj_match(&m->b[i],q))return 0;
 DJBinding*b=&m->b[a];
 b->enabled=1;b->channel=q->channel;b->type=q->type;b->number=q->number;
 b->previous=-1;b->down=0;return 1;
}
static inline int dj_mode(const DJBinding*b){
 return b->type==DJ_BEND && b->mode!=DJ_LINEAR?DJ_ABS:b->mode;
}
static inline int dj_decode(DJMap*m,const unsigned char*msg,int*action,double*out){
 DJMessage q;if(!dj_message(msg,&q))return 0;
 for(int i=0;i<DJ_COUNT;i++){
  DJBinding*b=&m->b[i];if(!dj_match(b,&q))continue;
  *action=i;
  if(i==DJ_JOG){int delta=0,mode=dj_mode(b),v=q.value;
   if(mode==DJ_ABS||mode==DJ_LINEAR){
    if(b->previous>=0){
     delta=v-b->previous;
     if(mode==DJ_ABS){if(delta>q.range/2)delta-=q.range;if(delta< -q.range/2)delta+=q.range;}
    }
    b->previous=v;
   }else if(mode==DJ_TWOS)delta=v>=64?v-128:v;
   else if(mode==DJ_OFFSET)delta=v-64;
   else delta=v>=64?-(v-64):v;
   *out=(b->invert?-1.:1.)*delta*b->scale/q.range;
  }else if(i==DJ_FADER){*out=(double)q.value/(q.range-1);if(b->invert)*out=1.-*out;}
  else {int down=dj_down(&q);if(b->invert)down=!down;
   *out=i==DJ_TOUCH||i>=DJ_FX_FIRST?down:(down&&!b->down);
   if(i==DJ_TOUCH&&down&&!b->down)m->b[DJ_JOG].previous=-1;
   b->down=down;
  }
  return 1;
 }
 return 0;
}
static inline int dj_enum(const char*s,const char*const*items,int n){
 for(int i=0;i<n;i++){if(!strcmp(s,items[i]))return i;}
 return -1;
}
static inline int dj_load(DJMap*m,const char*path){
 FILE*f=fopen(path,"r");if(!f)return 0;
 DJMap result;dj_init(&result);
 char line[256],action[24],type[24],mode[24];int ch,n,inv;double scale;
 while(fgets(line,sizeof line,f)){
  if(sscanf(line,"settings %23s %lf %d",mode,&scale,&inv)==3){
   int k=dj_enum(mode,dj_modes,DJ_MODES);
   if(k>=0&&isfinite(scale)&&scale>0&&scale<=100&&(inv==0||inv==1)){
    result.b[DJ_JOG].mode=k;result.b[DJ_JOG].scale=scale;result.b[DJ_JOG].invert=inv;
   }
   continue;
  }
  if(sscanf(line,"%23s %d %23s %d %23s %lf %d",action,&ch,type,&n,mode,&scale,&inv)!=7)continue;
  int a=dj_enum(action,dj_names,DJ_COUNT),t=dj_enum(type,dj_types,3),k=dj_enum(mode,dj_modes,DJ_MODES);
  if(a<0||ch<1||ch>16||t<0||n<0||n>127||k<0||!isfinite(scale)||scale<=0||scale>100||inv<0||inv>1)continue;
  if(a!=DJ_JOG&&k!=DJ_ABS)continue;
  DJMessage q={ch,t,t==DJ_BEND?0:n,0,128};
  if(dj_bind(&result,a,&q)==1){
   result.b[a].mode=k;result.b[a].scale=scale;result.b[a].invert=inv;
  }
 }
 int ok=!ferror(f);
 fclose(f);
 if(ok)*m=result;
 return ok;
}
/* Worker/shutdown only. A failed save never truncates a previous profile. */
static inline int dj_save(const DJMap*m,const char*path){
 char tmp[4096];
 int len=snprintf(tmp,sizeof tmp,"%s.XXXXXX",path);
 if(!*path||len<0||(size_t)len>=sizeof tmp)return 0;
 int fd=mkstemp(tmp);if(fd<0)return 0;
 FILE*f=fdopen(fd,"w");if(!f){close(fd);unlink(tmp);return 0;}
 const DJBinding*j=&m->b[DJ_JOG];
 int ok=fprintf(f,"# MPC DJ MIDI profile\nsettings %s %.9g %d\n",
                dj_modes[j->mode],j->scale,j->invert)>0;
 for(int i=0;i<DJ_COUNT&&ok;i++){
  const DJBinding*b=&m->b[i];
  if(b->enabled)ok=fprintf(f,"%s %d %s %d %s %.9g %d\n",dj_names[i],b->channel,
                           dj_types[b->type],b->number,dj_modes[b->mode],b->scale,b->invert)>0;
 }
 if(ok)ok=!fflush(f)&&!fsync(fd);
 if(fclose(f))ok=0;
 if(ok)ok=rename(tmp,path)==0;
 if(!ok)unlink(tmp);
 return ok;
}
#endif
