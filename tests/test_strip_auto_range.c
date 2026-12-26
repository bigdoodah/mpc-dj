#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "dj_mapping.h"
#include "strip_auto_range.h"

/* Brute force oracle: no dependency on the run-based allocator. */
static int oracle(const unsigned char used[128],int count,int *lo,int *hi){
    int best=0;
    for(int a=0;a<128;a++){
        for(int b=a;b<128&&b<a+count&&!used[b];b++){
            int n=b-a+1;
            if(n<2)continue;
            if(n>best||(n==best&&a%12==0&&*lo%12!=0)){
                *lo=a;*hi=b;best=n;
            }
        }
    }
    return best;
}
static void verify(const unsigned char used[128],int count){
    unsigned char original[128];memcpy(original,used,128);
    int lo=-1,hi=-1,reflo=-1,refhi=-1;
    int got=strip_suggest(used,count,&lo,&hi),ref=oracle(used,count,&reflo,&refhi);
    assert(got==ref&&lo==reflo&&hi==refhi);
    assert(!memcmp(original,used,128));
    if(got){
        assert(lo>=0&&hi<128&&hi-lo+1==got&&got<=count);
        for(int i=lo;i<=hi;i++)assert(!used[i]);
    }
}
int main(void){
    unsigned char used[128]={0};
    unsigned cases=0;
    for(int count=2;count<=128;count++){verify(used,count);cases++;}
    memset(used,1,128);
    for(int count=2;count<=128;count++){verify(used,count);cases++;}
    for(int occupied=0;occupied<128;occupied++){
        memset(used,0,128);used[occupied]=1;
        for(int count=2;count<=128;count++){verify(used,count);cases++;}
    }
    uint32_t seed=0x145571u;
    for(int k=0;k<4096;k++){
        for(int i=0;i<128;i++){
            seed=seed*1664525u+1013904223u;
            used[i]=(seed>>24)<(unsigned)(k%257);
        }
        verify(used,2+(k%127));cases++;
    }
    memset(used,1,128);used[126]=used[127]=0;verify(used,16);cases++;
    int lo=-1,hi=-1;assert(!strip_suggest(used,1,&lo,&hi)&&!strip_suggest(used,129,&lo,&hi));
    printf("PASS %u range allocations: exact lengths, fragmented/exhausted maps, C-root tie break, note 127 and no mutation\n",cases);

    DJMap a,b;dj_init(&a);dj_init(&b);uint16_t notes[128]={0};
    DJMessage note={1,DJ_NOTE,24,100,128},other={2,DJ_NOTE,24,100,128};
    DJMessage cc={1,DJ_CC,24,64,128},bend={1,DJ_BEND,0,8192,16384};
    assert(dj_bind(&a,DJ_CUE1,&note)==1);
    assert(dj_bind(&a,DJ_CUE2,&note)==0);
    assert(dj_bind(&a,DJ_FADER,&cc)==1);
    assert(dj_bind(&a,DJ_JOG,&bend)==1);
    assert(dj_bind(&b,DJ_CUE1,&other)==1);
    dj_note_addresses(&a,notes);dj_note_addresses(&b,notes);
    for(int i=0;i<128;i++)assert(notes[i]==(i==24?3:0));
    puts("PASS note reservations union across profiles; CC/bend distinct; duplicate rejection");
    return 0;
}
