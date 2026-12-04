#ifndef VS_PHRASES_H
#define VS_PHRASES_H
#include <stddef.h>
#include <stdint.h>
#define VS_TAKE_SLOTS 4
#define VS_TAKE_POINTS 12000
#define VS_TAKE_MAX_BYTES (12u+VS_TAKE_SLOTS*(32u+VS_TAKE_POINTS*16u))
typedef struct { float at,step,gain; uint32_t flags; } VSTakePoint;
typedef struct { uint32_t count,slot,source,rate,hop,note,span; } VSTakeInfo;
typedef struct {
    VSTakePoint points[VS_TAKE_SLOTS+1][VS_TAKE_POINTS];
    VSTakeInfo take[VS_TAKE_SLOTS],draft;
    unsigned char buffer[VS_TAKE_SLOTS],staging;
    int pick,record,play,learn,message;
    unsigned countdown;
    double cursor,position;
} VSTakeBank;
size_t vs_takes_pack(const void*,void*,size_t);
int vs_takes_valid(const void*,size_t);
void vs_takes_restore(void*,const void*,size_t);
typedef struct VSTakeExport VSTakeExport;
VSTakeExport *vs_take_export_claim(void*);
void vs_take_export_write(VSTakeExport*,char status[64]);
void vs_take_export_done(void*,const char*);
#endif
