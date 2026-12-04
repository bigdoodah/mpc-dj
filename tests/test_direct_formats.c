/* Integration test for the real native file browser and asynchronous FFmpeg decode. */
#include "engine.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static void sleep_ms(int ms){struct timespec t={ms/1000,(ms%1000)*1000000L};nanosleep(&t,NULL);}
static int wait_contains(const mpc_engine_t *e,void *d,const char *key,const char *word){
    char buf[256];
    for(int i=0;i<250;i++){
        if(e->get_param(d,key,buf,sizeof(buf))>0&&strstr(buf,word))return 1;
        sleep_ms(20);
    }
    return 0;
}
int main(int argc,char **argv){
    if(argc!=3)return 2;
    const mpc_engine_t *e=mpc_engine();void *d=e->create(argv[1]);assert(d);
    assert(wait_contains(e,d,"browse_row1",argv[2]));
    e->set_param(d,"browse_row1","1");
    e->set_param(d,"browse_load","On");
    assert(wait_contains(e,d,"browse_status","Loaded slot 1"));
    e->set_param(d,"deck_play","On");
    int16_t samples[256*2];
    double sum=0;
    for(int j=0;j<16;j++){
        e->render(d,samples,256);
        for(size_t i=0;i<512;i++)sum+=abs(samples[i]);
    }
    char s[256];e->get_param(d,"loaded_name",s,sizeof(s));assert(!strcmp(s,argv[2]));
    assert(sum>20000);
    printf("PASS native browser decoded %s with %.0f audio magnitude\n",argv[2],sum);
    e->destroy(d);
    return 0;
}
