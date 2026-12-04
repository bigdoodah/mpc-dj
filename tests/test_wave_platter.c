/* Regression tests for native waveform / visible motor phase / brake / scrub.
 * These do not certify the MPC's touchscreen UI/animation host behavior. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>
#include "engine.h"

#define RATE 44100
static void fail(const char *message){fprintf(stderr,"FAIL wave/platter: %s\n",message);exit(2);}
static double phase(void *deck,const mpc_engine_t *api){char b[64]={0};
    if(!api->get_param(deck,"spin_phase",b,sizeof b))fail("missing spin phase");
    return atof(b);
}
static void pump(const mpc_engine_t*api,void *d,int frames){int16_t out[256];
    while(frames>0){int take=frames>128?128:frames;api->render(d,out,take);frames-=take;}
}
static double distance_forward(double a,double b){double delta=b-a; if(delta<0)delta+=1.;return delta;}
int main(int argc,char **argv){
    const mpc_engine_t *api=mpc_engine();
    if(argc!=2)fail("pass fixture folder");
    void *d=api->create(argv[1]);if(!d)fail("create");
    api->set_param(d,"deck_play","On");
    double first=phase(d,api);
    pump(api,d,RATE);double spun=phase(d,api);
    if(distance_forward(first,spun)<.28)fail("PLAY did not visibly rotate the platter after one second");
    api->set_param(d,"deck_stop","On");
    double before=phase(d,api); pump(api,d,RATE/5);double coast=phase(d,api);
    if(distance_forward(before,coast)<.025)fail("STOP immediately froze rather than coasted");
    pump(api,d,RATE*4);double nearstop=phase(d,api);
    pump(api,d,RATE/5);double afterstop=phase(d,api);
    if(distance_forward(nearstop,afterstop)>.002)fail("platter did not slow to a stop");
    api->set_param(d,"deck_play","On"); pump(api,d,RATE/2);
    before=phase(d,api);pump(api,d,RATE/5);coast=phase(d,api);
    if(distance_forward(before,coast)<.07)fail("PLAY did not restart the record");
    float lowest=10, highest=0;
    for(int i=0;i<24;i++){
        char key[32],buf[64];snprintf(key,sizeof key,"wave_bin_%02d",i);
        if(!api->get_param(d,key,buf,sizeof buf))fail("missing waveform bin");
        float v=strtof(buf,NULL);if(v<lowest)lowest=v;if(v>highest)highest=v;
    }
    if(highest<.5f||lowest>1.001f)fail("sample-derived wave bins are not populated");
    api->set_param(d,"wave_scrub","0.73");
    char b[64]={0};api->get_param(d,"wave_scrub",b,sizeof b);
    if(fabsf(strtof(b,NULL)-.73f)>.001f)fail("waveform scrub parameter didn't follow dragging");
    api->set_param(d,"touch_x","0.9");pump(api,d,256);
    api->set_param(d,"touch_y","0.20");pump(api,d,128);api->get_param(d,"platter",b,sizeof b);
    if(fabs(strtod(b,NULL))<.005)fail("XY vinyl touch did not update scratch angle");
    api->set_param(d,"slot","2");api->get_param(d,"waveform_revision",b,sizeof b);
    if(strtoul(b,NULL,10)==0)fail("switching sample didn't trigger waveform revision");
    api->destroy(d);
    printf("PASS: actual sample waveform bins, waveform scrub input, XY platter, PLAY spin, STOP coast and brake\n");
    return 0;
}
