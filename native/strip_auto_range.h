#ifndef VS_STRIP_AUTO_RANGE_H
#define VS_STRIP_AUTO_RANGE_H
/* Find the largest free contiguous interval up to the requested size.
 * Among equal sizes prefer a C root, then the lowest MIDI note. Return the
 * actual number of notes (0 if fewer than 2). Never mutate the input or
 * pretend to reprogram the physical controller. O(128), no allocation. */
static inline int strip_suggest(const unsigned char used[128],int count,int *lo,int *hi){
    if(count<2||count>128)return 0;
    int best=0;
    for(int i=0;i<128;){
        if(used[i]){i++;continue;}
        int start=i;
        while(i<128&&!used[i])i++;
        int span=i-start;
        if(span>count)span=count;
        if(span<2)continue;
        int c=(start+11)/12*12;
        if(c+span<=i)start=c;
        if(span>best||(span==best&&start%12==0&&*lo%12!=0)){
            best=span;*lo=start;*hi=start+span-1;
        }
    }
    return best;
}
#endif
