/* Linux evdev reader and M7G routing. No input injection or device grab. */
#ifndef VS_RAW_TOUCH_H
#define VS_RAW_TOUCH_H
#include <linux/input.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>

enum { VS_RT_DOWN=1, VS_RT_MOVE, VS_RT_UP, VS_RT_CANCEL, VS_RT_REBASE };
enum { VS_RT_FALLBACK, VS_RT_READY, VS_RT_ACTIVE, VS_RT_USED };
#define VS_RT_SLOTS 32
typedef struct { int kind; double x,y,t; } VSRawPoint;
typedef struct { int id,x,y,have; } VSRawSlot;
typedef struct {
    VSRawSlot slots[VS_RT_SLOTS];
    struct input_absinfo x,y;
    int mt,n,slot,owner,blocked,dropped,dirty,rotation;
} VSRawParser;
void vs_rt_init(VSRawParser*,int mt,int n,int rotation,struct input_absinfo,struct input_absinfo);
int vs_rt_parse(VSRawParser*,const struct input_event*,VSRawPoint*);

typedef struct {
    double x,y,tx,ty,down_time,tail,cy;
    int invert_host_y,learned_y,matched_y;
    double match_raw_y,match_host_y;
    double lift_at,lift_x,lift_y;
    VSRawPoint point, previous;
    int mask,down,owned,status;
} VSRawRoute;
/* All route functions run under the same mutex as the engine. */
typedef void (*VSRawSink)(void*,int,double,double,double);
int vs_rt_host(VSRawRoute*,int axis,double value,double now,VSRawSink,void*);
void vs_rt_flush(VSRawRoute*,double now,VSRawSink,void*);
void vs_rt_point(VSRawRoute*,const VSRawPoint*,double now,VSRawSink,void*);

typedef struct {
    VSRawRoute route;
    pthread_t thread;
    pthread_mutex_t *lock;
    _Atomic int stop;
    int started;
    char config[4096];
    void *sink_arg;
    VSRawSink sink;
    void (*dispatch)(void*,const VSRawPoint*);
    void *dispatch_arg;
} VSRawReader;
void vs_rt_start(VSRawReader*,pthread_mutex_t*,const char*,void*,VSRawSink);
void vs_rt_stop(VSRawReader*);
double vs_rt_now(void);
#endif
