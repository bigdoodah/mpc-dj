#include "engine.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc, char **argv){
    assert(argc==2);
    const mpc_engine_t *e=mpc_engine();
    void *d=e->create(argv[1]);assert(d);
    char out[128];
    e->set_param(d,"deck_stop","On"); e->get_param(d,"motor",out,sizeof(out));assert(strcmp(out,"Off")==0);
    e->set_param(d,"deck_play","On"); e->get_param(d,"motor",out,sizeof(out));assert(strcmp(out,"On")==0);
    for(int i=0;i<3;i++)e->set_param(d,"test_tap","On");
    e->get_param(d,"test_count",out,sizeof(out));assert(strstr(out,"TAPS: 3")!=NULL);
    e->get_param(d,"touch",out,sizeof(out));assert(strcmp(out,"Off")==0);
    int16_t audio[256];e->render(d,audio,128);
    e->set_param(d,"platter","0.1");e->render(d,audio,128);
    e->set_param(d,"platter","0.4");for(int i=0;i<6;i++)e->render(d,audio,128);e->get_param(d,"debug_speed",out,sizeof(out));
    assert(atof(out)>.1); /* new: platter controls scratch while GRAB is Off */
    e->destroy(d);puts("PASS: Key37 PLAY, STOP, TEST, and platter motion without GRAB");
    return 0;
}
