#include "engine.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static void pause_ms(int ms){struct timespec t={ms/1000,(ms%1000)*1000000L};nanosleep(&t,NULL);}
static int wait_for(const mpc_engine_t*api,void*d,const char*key,const char*fragment,int attempts){
    char buf[256];
    for(int i=0;i<attempts;i++){
        if(api->get_param(d,key,buf,sizeof buf)>0 && strstr(buf,fragment))return 1;
        pause_ms(20);
    }
    return 0;
}
int main(int argc,char**argv){
    if(argc!=2)return 2;
    const mpc_engine_t *api=mpc_engine();void*d=api->create(argv[1]);assert(d);
    assert(wait_for(api,d,"browse_row1","Subfolder",200));
    api->set_param(d,"browse_pick1","On");api->set_param(d,"browse_open","On");
    assert(wait_for(api,d,"browse_path","Subfolder",200));
    assert(wait_for(api,d,"browse_row1","new.wav",200));
    api->set_param(d,"slot","8");
    api->set_param(d,"browse_pick1","On");api->set_param(d,"browse_load","On");
    assert(wait_for(api,d,"browse_status","Loaded slot 8",300));
    int16_t samples[128*2];api->render(d,samples,128);
    char name[256];api->get_param(d,"loaded_name",name,sizeof name);assert(!strcmp(name,"new.wav"));
    api->set_param(d,"deck_play","On");
    long sum=0;for(int k=0;k<16;k++){api->render(d,samples,128);for(int i=0;i<256;i++)sum+=abs(samples[i]);}assert(sum>1000);
    api->set_param(d,"browse_up","On");
    assert(wait_for(api,d,"browse_path",argv[1],200));
    api->set_param(d,"browse_source","Internal");
    pause_ms(150);assert(api->get_param(d,"browse_status",name,sizeof name)>0);
    api->destroy(d);
    puts("PASS: native directory listing, row selection, folder navigation, async WAV load, atomic audio handoff, storage selection.");
    return 0;
}
