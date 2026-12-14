#ifndef _GNU_SOURCE
#define _GNU_SOURCE 1
#endif
#include "raw_touch.h"
#include <dirent.h>
#include <fcntl.h>
#include <errno.h>
#include <math.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>

#define RT_PAIR .055
#define RT_ACQUIRE .14
#define RT_LIFT_GRACE .030
#define RT_HALF 266.
#define RT_CX 294.
#define RT_D(a,b) (fabs((a)-(b)))
double vs_rt_now(void){
    struct timespec t;
    if(clock_gettime(CLOCK_MONOTONIC,&t))return 0.;
    return (double)t.tv_sec+t.tv_nsec*1e-9;
}
void vs_rt_init(VSRawParser*p,int mt,int n,int rotation,struct input_absinfo x,struct input_absinfo y){
    *p=(VSRawParser){.mt=mt,.n=n,.owner=-1,.rotation=rotation,.x=x,.y=y};
    for(int i=0;i<n;i++)p->slots[i].id=-1;
    if(!mt){p->slots[0].x=x.value;p->slots[0].y=y.value;p->slots[0].have=3;}
}
static double normalize(int v,struct input_absinfo a){
    return fmin(1.,fmax(0.,((double)v-a.minimum)/((double)a.maximum-a.minimum)));
}
int vs_rt_parse(VSRawParser*p,const struct input_event*e,VSRawPoint*out){
    const double t=(double)e->input_event_sec+e->input_event_usec*1e-6;
    if(e->type==EV_SYN && e->code==SYN_DROPPED){
        p->dropped=1;p->owner=-1;
        *out=(VSRawPoint){.kind=VS_RT_CANCEL,.t=t};
        return 1;
    }
    if(p->dropped)return 0; /* the reader re-queries slot state at the next report */
    if(e->type==EV_ABS){
        if(p->mt&&e->code==ABS_MT_SLOT){
            p->slot=e->value>=0&&e->value<p->n?e->value:-1;
            return 0;
        }
        if(p->slot<0)return 0;
        VSRawSlot*s=&p->slots[p->slot];
        if(p->mt && e->code==ABS_MT_TRACKING_ID){
            if(s->id!=e->value){
                if(p->owner==p->slot&&s->id>=0){
                    /* A replacement without a lift frame is not a clean flick. */
                    p->dirty|=e->value<0?2:4;
                }
                s->id=e->value;
            }
        }else if(e->code==(p->mt?ABS_MT_POSITION_X:ABS_X)){
            s->x=e->value;s->have|=1;if(p->slot==p->owner)p->dirty|=1;
        }else if(e->code==(p->mt?ABS_MT_POSITION_Y:ABS_Y)){
            s->y=e->value;s->have|=2;if(p->slot==p->owner)p->dirty|=1;
        }
    }else if(!p->mt&&e->type==EV_KEY&&e->code==BTN_TOUCH){
        if(!e->value&&p->owner==0)p->dirty|=2;
        p->slots[0].id=e->value?0:-1;
    }else if(e->type==EV_SYN&&e->code==SYN_REPORT){
        int n=0,only=-1;
        for(int i=0;i<p->n;i++)if(p->slots[i].id>=0){n++;only=i;}
        int kind=0, i=p->owner, dirty=p->dirty;
        p->dirty=0;
        if(i>=0 && ((dirty&6)||p->slots[i].id<0)){
            p->owner=-1;p->blocked=n!=0;
            kind=dirty&4?VS_RT_CANCEL:VS_RT_UP;
        }else if(i>=0 && (dirty&1))kind=VS_RT_MOVE;
        else if(i<0 && !p->blocked && n==1 && p->slots[only].have==3){
            p->owner=i=only;kind=VS_RT_DOWN;
        }else if(i<0 && n>1)p->blocked=1;
        if(!n)p->blocked=0;
        if(!kind)return 0;
        double x=normalize(p->slots[i].x,p->x),y=normalize(p->slots[i].y,p->y);
        *out=(VSRawPoint){.kind=kind,.t=t};
        switch(p->rotation){
        case 90: out->x=1.-y;out->y=x;break;
        case 180:out->x=1.-x;out->y=1.-y;break;
        case 270:out->x=y;out->y=1.-x;break;
        default:out->x=x;out->y=y;break;
        }
        return 1;
    }
    return 0;
}
static void emit(const VSRawRoute*r,const VSRawPoint*p,VSRawSink sink,void*a){
    sink(a,p->kind,(p->x*1280.-RT_CX)/(2.*RT_HALF)+.5,
         (p->y*800.-r->cy)/(2.*RT_HALF)+.5,p->t);
}
/* Raw X/Y are always upright screen coordinates, so physical clockwise
 * is positive even when the host XYPad reports Y in the opposite direction.
 * The skin pair gates ownership and is used only to place the spindle. */
static int sense_y(const VSRawRoute*r){return r->invert_host_y>=0?r->invert_host_y:(r->learned_y==2);}
static double center_y(double screen_y,double host_y,int inverted){
    return screen_y*800.-(host_y-.5)*2.*RT_HALF*(inverted?-1.:1.);
}
static int valid_y(double y){return y>=278.&&y<=491.;}
static void claim(VSRawRoute*r,double now,VSRawSink sink,void*a){
    if(r->owned||!r->down||r->mask!=3||
       RT_D(r->tx,r->ty)>RT_PAIR||now-fmin(r->tx,r->ty)>RT_ACQUIRE||
       now-r->down_time>RT_ACQUIRE||RT_D(fmax(r->tx,r->ty),r->point.t)>RT_PAIR)return;
    if(hypot(r->x-.5,r->y-.5)<.10 || hypot(r->x-.5,r->y-.5)>.515)return;
    if(RT_D(r->point.x*1280.,RT_CX+(r->x-.5)*2.*RT_HALF)>52.)return;
    double cy=center_y(r->point.y,r->y,sense_y(r));
    if(r->invert_host_y<0&&!r->learned_y){
        const double other=center_y(r->point.y,r->y,1);
        if(valid_y(other)&&(!valid_y(cy)||RT_D(other,395.)<RT_D(cy,395.)))cy=other;
    }
    if(!valid_y(cy)||hypot(r->point.x*1280.-RT_CX,r->point.y*800.-cy)>RT_HALF+12.)return;
    r->cy=cy;r->owned=1;r->status=VS_RT_ACTIVE;r->lift_at=0.;
    r->match_raw_y=r->point.y;r->match_host_y=r->y;r->matched_y=0;
    /* Only after host confirmation, recover the last short stroke from
     * this contact. Never infer a flick from a stale or off-disc point. */
    VSRawPoint p=r->previous;
    const double dt=r->point.t-p.t;
    const double radius=hypot(p.x*1280.-RT_CX,p.y*800.-cy);
    if(r->point.kind==VS_RT_MOVE && dt>=.002 && dt<=.030 &&
       radius>=.22*RT_HALF && radius<=RT_HALF &&
       (p.x!=r->point.x || p.y!=r->point.y)){
        p.kind=VS_RT_DOWN;
        emit(r,&p,sink,a);
        emit(r,&r->point,sink,a);
        return;
    }
    p=r->point;p.kind=VS_RT_DOWN;
    emit(r,&p,sink,a);
}
static void learn_y(VSRawRoute*r,double value,double now,VSRawSink sink,void*a){
    if(r->invert_host_y>=0||r->matched_y||RT_D(now,r->point.t)>.034||RT_D(value,.5)<.001)return;
    const double raw_delta=(r->point.y-r->match_raw_y)*800.;
    const double host_delta=(value-r->match_host_y)*2.*RT_HALF;
    if(RT_D(raw_delta,0.)<24.||RT_D(host_delta,0.)<24.||
       RT_D(fabs(raw_delta),fabs(host_delta))>16.)return;
    const int inverted=raw_delta*host_delta<0.;
    const double cy=center_y(r->point.y,value,inverted);
    if(!valid_y(cy))return;
    r->learned_y=inverted?2:1;r->matched_y=1;
    /* Keep position continuous when correcting the spindle mid-gesture.
     * A coordinate calibration itself must never count as a flick. */
    if(RT_D(cy,r->cy)>18.){
        r->cy=cy;
        VSRawPoint p=r->point;p.kind=VS_RT_REBASE;
        emit(r,&p,sink,a);
    }
}
int vs_rt_host(VSRawRoute*r,int axis,double value,double now,VSRawSink sink,void*a){
    if(r->owned){
        if(axis==0){r->x=value;r->tx=now;}
        else {r->y=value;r->ty=now;learn_y(r,value,now,sink,a);}
        if(RT_D(r->x,.5)<.001 && RT_D(r->y,.5)<.001 &&
           hypot(r->point.x*1280.-RT_CX,r->point.y*800.-r->cy)>.135*(2.*RT_HALF)){
            if(!r->lift_at){
                r->lift_at=now+RT_LIFT_GRACE;
                r->lift_x=r->point.x;r->lift_y=r->point.y;
            }
        }else r->lift_at=0.;
        return 1;
    }
    if(now<r->tail && RT_D(value,.5)<.001)return 1;
    if(!r->status)return 0;
    if(axis==0){r->x=value;r->tx=now;r->mask|=1;}
    else {r->y=value;r->ty=now;r->mask|=2;}
    claim(r,now,sink,a);
    return r->owned;
}
void vs_rt_flush(VSRawRoute*r,double now,VSRawSink sink,void*a){
    if(!r->owned||!r->lift_at||now<r->lift_at)return;
    /* Host reports lift, but the native tracking ID did not end. Resume
     * safely without inventing release velocity. A silent hold alone is
     * never treated as lift. Native UP or continued motion wins the race. */
    const VSRawPoint cancel={.kind=VS_RT_CANCEL,.t=now};
    vs_rt_point(r,&cancel,now,sink,a);
}
void vs_rt_point(VSRawRoute*r,const VSRawPoint*p,double now,VSRawSink sink,void*a){
    switch(p->kind){
    case VS_RT_DOWN:
        r->down=1;r->down_time=p->t;r->previous=*p;r->point=*p;r->tail=0.;
        claim(r,now,sink,a);break;
    case VS_RT_MOVE:
        if(r->lift_at&&hypot((p->x-r->lift_x)*1280.,(p->y-r->lift_y)*800.)>=4.)
            r->lift_at=0.;
        r->previous=r->point;
        r->point=*p;
        if(r->owned)emit(r,p,sink,a);
        else claim(r,now,sink,a);
        break;
    case VS_RT_UP:case VS_RT_CANCEL:
        if(r->owned){
            if(p->kind==VS_RT_UP)emit(r,p,sink,a);
            else sink(a,VS_RT_CANCEL,0.,0.,p->t);
            r->tail=now+.075;
            r->status=p->kind==VS_RT_UP?VS_RT_USED:VS_RT_READY;
        }
        r->owned=r->down=r->mask=0;r->lift_at=0.;
        break;
    }
}

#define NWORDS(max) ((max)/(8*sizeof(unsigned long))+1)
static int bit(const unsigned long*b,unsigned n){return !!(b[n/(8*sizeof(*b))] & (1ul<<(n%(8*sizeof(*b)))));}
static int sync_state(int fd,VSRawParser*p){
    if(p->mt){
        int ids[VS_RT_SLOTS+1]={ABS_MT_TRACKING_ID};
        const size_t bytes=(p->n+1)*sizeof(int);
        struct input_absinfo slot;
        if(ioctl(fd,EVIOCGMTSLOTS(bytes),ids)<0 || ioctl(fd,EVIOCGABS(ABS_MT_SLOT),&slot)<0)return 0;
        p->slot=slot.value>=0&&slot.value<p->n?slot.value:-1;
        for(int i=0;i<p->n;i++){p->slots[i].id=ids[i+1];if(ids[i+1]>=0)p->blocked=1;}
        int xs[VS_RT_SLOTS+1]={ABS_MT_POSITION_X},ys[VS_RT_SLOTS+1]={ABS_MT_POSITION_Y};
        if(ioctl(fd,EVIOCGMTSLOTS(bytes),xs)>=0 && ioctl(fd,EVIOCGMTSLOTS(bytes),ys)>=0){
            for(int i=0;i<p->n;i++){
                p->slots[i].x=xs[i+1];p->slots[i].y=ys[i+1];p->slots[i].have=3;
            }
        }
    }else{
        unsigned long keys[NWORDS(KEY_MAX)]={0};
        if(ioctl(fd,EVIOCGKEY(sizeof keys),keys)<0)return 0;
        if(bit(keys,BTN_TOUCH)){p->slots[0].id=0;p->blocked=1;}
    }
    return 1;
}
static int find_panel(VSRawParser*out,int rotation){
    DIR*d=opendir("/dev/input");
    if(!d)return -1;
    int best=-1,score_best=0;struct dirent*e;
    while((e=readdir(d))){
        unsigned number;char extra;
        if(sscanf(e->d_name,"event%u%c",&number,&extra)!=1)continue;
        char path[96];snprintf(path,sizeof path,"/dev/input/event%u",number);
        int fd=open(path,O_RDONLY|O_NONBLOCK|O_CLOEXEC|O_NOFOLLOW);
        if(fd<0)continue;
        unsigned long props[NWORDS(INPUT_PROP_MAX)]={0},abs[NWORDS(ABS_MAX)]={0},keys[NWORDS(KEY_MAX)]={0};
        char name[128]={0},link[512]={0};
        struct input_id id;
        snprintf(path,sizeof path,"/sys/class/input/event%u",number);
        ssize_t len=readlink(path,link,sizeof(link)-1);
        if(len>0)link[len]=0;
        if(strstr(link,"/virtual/")||(ioctl(fd,EVIOCGID,&id)==0&&id.bustype==BUS_VIRTUAL)){close(fd);continue;}
        (void)ioctl(fd,EVIOCGPROP(sizeof props),props);
        (void)ioctl(fd,EVIOCGNAME(sizeof name-1),name);
        const int direct=bit(props,INPUT_PROP_DIRECT);
        if(ioctl(fd,EVIOCGBIT(EV_ABS,sizeof abs),abs)<0 || bit(props,INPUT_PROP_POINTER)){close(fd);continue;}
        const int mt=bit(abs,ABS_MT_SLOT)&&bit(abs,ABS_MT_TRACKING_ID)&&
            bit(abs,ABS_MT_POSITION_X)&&bit(abs,ABS_MT_POSITION_Y);
        const int named=!!(strcasestr(name,"touchscreen")||strcasestr(name,"goodix")||
                           strcasestr(name,"ili2117"));
        if(strcasestr(name,"touchpad")||strcasestr(name,"trackpad")||(!direct&&!named&&!mt)){
            close(fd);continue;
        }
        if(!mt&&(!(bit(abs,ABS_X)&&bit(abs,ABS_Y))||
           ioctl(fd,EVIOCGBIT(EV_KEY,sizeof keys),keys)<0||!bit(keys,BTN_TOUCH))){close(fd);continue;}
        int score=4*direct+2*named+mt+1;
        if(score<=score_best){close(fd);continue;}
        struct input_absinfo x,y,slot={0};int n=1,clock_id=CLOCK_MONOTONIC;
        if(ioctl(fd,EVIOCGABS(mt?ABS_MT_POSITION_X:ABS_X),&x)<0 || x.maximum<=x.minimum ||
           ioctl(fd,EVIOCGABS(mt?ABS_MT_POSITION_Y:ABS_Y),&y)<0 || y.maximum<=y.minimum ||
           ioctl(fd,EVIOCSCLOCKID,&clock_id)<0){close(fd);continue;}
        if(mt){
            if(ioctl(fd,EVIOCGABS(ABS_MT_SLOT),&slot)<0||slot.minimum!=0||
               slot.maximum<0||slot.maximum>=VS_RT_SLOTS){close(fd);continue;}
            n=slot.maximum+1;
        }
        VSRawParser p;vs_rt_init(&p,mt,n,rotation,x,y);
        if(!sync_state(fd,&p)){close(fd);continue;}
        if(best>=0)close(best);
        best=fd;score_best=score;*out=p;
    }
    closedir(d);return best;
}
static void change_state(VSRawReader*r,int status){
    pthread_mutex_lock(r->lock);
    if(!status){
        VSRawPoint cancel={.kind=VS_RT_CANCEL,.t=vs_rt_now()};
        vs_rt_point(&r->route,&cancel,cancel.t,r->sink,r->sink_arg);
    }
    r->route.status=status;
    pthread_mutex_unlock(r->lock);
}
static void *rt_worker(void*arg){
    VSRawReader*r=arg;int rotation=90,enabled=1,invert_y=-1;
    FILE*f=r->config[0]?fopen(r->config,"r"):NULL;
    if(f){
        char line[96];
        while(fgets(line,sizeof line,f)){
            int v;
            if(sscanf(line,"rotate=%d",&v)==1&&(v==0||v==90||v==180||v==270))rotation=v;
            if(sscanf(line,"enabled=%d",&v)==1)enabled=!!v;
            if(sscanf(line,"invert_host_y=%d",&v)==1&&v>=-1&&v<=1)invert_y=v;
        }
        fclose(f);
    }
    pthread_mutex_lock(r->lock);
    r->route.invert_host_y=invert_y;
    pthread_mutex_unlock(r->lock);
    if(!enabled)return NULL;
    while(!atomic_load_explicit(&r->stop,memory_order_acquire)){
        VSRawParser p;
        int fd=find_panel(&p,rotation);
        if(fd<0){
            for(int i=0;i<50&&!atomic_load_explicit(&r->stop,memory_order_acquire);i++)poll(NULL,0,40);
            continue;
        }
        change_state(r,VS_RT_READY);
        struct pollfd wait={.fd=fd,.events=POLLIN};
        while(!atomic_load_explicit(&r->stop,memory_order_acquire)){
            int ok=poll(&wait,1,35);
            if(ok<=0)continue;
            if(wait.revents&(POLLERR|POLLHUP|POLLNVAL))break;
            struct input_event events[32];
            ssize_t len=read(fd,events,sizeof events);
            if(len<0&&(errno==EAGAIN||errno==EINTR))continue;
            if(len<=0||len%(ssize_t)sizeof events[0])break;
            int broken=0;
            for(size_t i=0;i<(size_t)len/sizeof events[0];i++){
                const struct input_event*e=&events[i];
                if(p.dropped&&e->type==EV_SYN&&e->code==SYN_REPORT){
                    /* Discard buffered coordinates after overrun. Reopen and
                     * start only after any fingers still down have lifted. */
                    broken=1;break;
                }
                VSRawPoint point;
                if(!vs_rt_parse(&p,e,&point))continue;
                if(r->dispatch){r->dispatch(r->dispatch_arg,&point);continue;}
                pthread_mutex_lock(r->lock);
                vs_rt_point(&r->route,&point,vs_rt_now(),r->sink,r->sink_arg);
                pthread_mutex_unlock(r->lock);
            }
            if(broken)break;
        }
        close(fd);change_state(r,VS_RT_FALLBACK);
    }
    return NULL;
}
void vs_rt_start(VSRawReader*r,pthread_mutex_t*lock,const char*path,void*deck,VSRawSink sink){
    r->lock=lock;r->sink=sink;r->sink_arg=deck;
    if(path&&path!=r->config&&strlen(path)<sizeof r->config)strcpy(r->config,path);
    atomic_init(&r->stop,0);
    r->started=pthread_create(&r->thread,NULL,rt_worker,r)==0;
}
void vs_rt_stop(VSRawReader*r){
    if(!r->started)return;
    atomic_store_explicit(&r->stop,1,memory_order_release);
    pthread_join(r->thread,NULL);
    r->started=0;
}
