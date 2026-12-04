/* Vinyl physics regression tests. Confirm on-device behavior separately. */
#include "engine.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#define SR 44100
static float val(const mpc_engine_t *a,void *d,const char *k){char b[80]; assert(a->get_param(d,k,b,sizeof b)>0);return strtof(b,NULL);}
static void pump(const mpc_engine_t *a,void *d,int frames){int16_t o[256];while(frames>0){int n=frames>128?128:frames; a->render(d,o,n); frames-=n;}}
static void chk(int ok,const char *s){if(!ok){fprintf(stderr,"FAIL vinyl physics: %s\n",s);exit(2);}}
int main(int argc,char **argv){
    chk(argc==2,"fixture folder");
    const mpc_engine_t *api=mpc_engine();void *d=api->create(argv[1]);chk(d!=NULL,"create");
    pump(api,d,SR);
    float head=val(api,d,"debug_head");
    api->set_param(d,"wave_scrub","0.20");
    chk(fabsf(val(api,d,"debug_head")-head)<.001f,"initial waveform touch must not jump playhead");
    pump(api,d,1470);head=val(api,d,"debug_head");
    api->set_param(d,"wave_scrub","0.50");
    chk(fabsf(val(api,d,"debug_head")-head)<.001f,"waveform movement must not teleport to file-wide seek");
    chk(val(api,d,"scratch")>0.15f,"waveform forward motion must set positive scratch velocity");
    pump(api,d,1024);
    api->set_param(d,"wave_scrub","0.32");
    chk(val(api,d,"scratch")<-.15f,"reverse stroke must change direction");
    pump(api,d,2048);
    chk(val(api,d,"debug_speed")<0.f,"reverse stroke must reverse actual sample playback");
    api->destroy(d);

    /* Both x/y writes can occur in one host UI frame; one angle update only. */
    d=api->create(argv[1]);chk(d!=NULL,"create second");
    api->set_param(d,"touch_x","0.90");
    api->set_param(d,"touch_y","0.50");
    chk(fabsf(val(api,d,"platter"))<.001f,"XY coordinates should be coalesced until audio block");
    pump(api,d,128);chk(fabsf(val(api,d,"platter"))<.001f,"right-facing finger angle");
    pump(api,d,1470);
    api->set_param(d,"touch_x","0.50");
    chk(fabsf(val(api,d,"platter"))<.001f,"X update alone must not fake a diagonal gesture");
    api->set_param(d,"touch_y","0.90");
    pump(api,d,128);
    chk(fabsf(val(api,d,"platter")-.25f)<.004f,"combined XY angle should be a quarter revolution");
    pump(api,d,1024);
    chk(val(api,d,"debug_speed")>1.f,"valid quarter turn must drive fast scratch");
    api->destroy(d);

    /* Stop the motor and let the record decay without holding a DC sample. */
    d=api->create(argv[1]);chk(d!=NULL,"create third");
    api->set_param(d,"deck_stop","On");pump(api,d,SR*5);
    int16_t buf[256];api->render(d,buf,128);long sum=0;
    for(int i=0;i<256;i++)sum+=labs(buf[i]);
    chk(sum<1000,"stationary vinyl should not output held-sample DC");
    api->destroy(d);
    puts("PASS: coherent X/Y gesture, waveform no-seek scratching, reverse audio velocity, stationary-groove silence.");
    return 0;
}
