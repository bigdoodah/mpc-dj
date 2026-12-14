/* Compare two local VST2 builds with 40 seconds of simulated live input per pass. */
#define _POSIX_C_SOURCE 200809L
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <dlfcn.h>

typedef struct AEffect AEffect;
typedef intptr_t(*Master)(AEffect*,int32_t,int32_t,intptr_t,void*,float);
struct AEffect {
 int32_t magic;intptr_t(*dispatcher)(AEffect*,int32_t,int32_t,intptr_t,void*,float);
 void(*process)(AEffect*,float**,float**,int32_t);
 void(*setParameter)(AEffect*,int32_t,float);float(*getParameter)(AEffect*,int32_t);
 int32_t numPrograms,numParams,numInputs,numOutputs,flags;
 intptr_t resvd1,resvd2;int32_t initialDelay,realQualities,offQualities;
 float ioRatio;void*object,*user;
 int32_t uniqueID,version;void(*processReplacing)(AEffect*,float**,float**,int32_t);
 void(*processDoubleReplacing)(AEffect*,double**,double**,int32_t);char future[56];
};
#include <time.h>
#include <assert.h>
static intptr_t host(AEffect*f,int32_t op,int32_t i,intptr_t v,void*p,float x){
    (void)f;(void)op;(void)i;(void)v;(void)p;(void)x;return 1;
}
static double seconds(void){
    struct timespec t;clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t);
    return t.tv_sec+t.tv_nsec*1e-9;
}
int main(int argc,char **argv){
    assert(argc==3);
    void*libs[2]; AEffect*(*create[2])(Master);
    for(int i=0;i<2;i++){
        libs[i]=dlopen(argv[i+1],RTLD_NOW|RTLD_LOCAL);assert(libs[i]);
        create[i]=dlsym(libs[i],"VSTPluginMain");assert(create[i]);
    }
    float l[128],r[128],*out[]={l,r};
    for(int round=0;round<6;round++)for(int j=0;j<2;j++){
        AEffect*f=create[(j+round)%2](host);assert(f);
        f->dispatcher(f,10,0,0,NULL,48000);
        f->setParameter(f,36,1);
        double energy=0.,start=seconds();
        for(int k=0;k<15000;k++){
            int phase=k%1500;
            if(phase==0)f->setParameter(f,236,1);
            if(phase==750)f->setParameter(f,74,1);
            if(phase>=750 && k%3==0){
                f->setParameter(f,48,.5+.4*cos(k*.03));
                f->setParameter(f,49,.5+.4*sin(k*.03));
            }
            if(phase==1499){f->setParameter(f,48,.5);f->setParameter(f,49,.5);}
            if(k%17==0)f->setParameter(f,7,(k/17)%2);
            f->processReplacing(f,NULL,out,128);
            for(int a=0;a<128;a++)energy+=fabs(l[a])+fabs(r[a]);
        }
        double elapsed=seconds()-start;
        assert(isfinite(energy)&&energy>1000.);
        printf("%d %d %.6f %.1f\n",round,f->version,elapsed,energy);
        f->dispatcher(f,1,0,0,NULL,0);
    }
}
