#ifndef VS_PHRASES_H
#define VS_PHRASES_H
#include <stddef.h>
#include <stdint.h>
#define VS_TAKE_SLOTS 4
#define VS_TAKE_POINTS 12000
#define VS_TAKE_MAX_BYTES (12u+VS_TAKE_SLOTS*(32u+VS_TAKE_POINTS*16u))
typedef struct { float at,step,gain; uint32_t flags; } VSTakePoint;
typedef struct { uint32_t count,slot,source,rate,hop,note,span; } VSTakeInfo;
int vs_takes_valid(const void*,size_t);
#endif
