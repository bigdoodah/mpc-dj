#define _POSIX_C_SOURCE 200809L
#include "engine.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>
#define TEST(x) do{if(!(x)){fprintf(stderr,"FAIL %s at %d\n",#x,__LINE__);return 2;}}while(0)
static int wait_for(const mpc_engine_t*a,void*d,const char*k,const char*part){char b[256];for(int i=0;i<200;i++){
 if(a->get_param(d,k,b,sizeof b)>0 && strstr(b,part))return 1;
 struct timespec ts={0,15000000};nanosleep(&ts,NULL);
}return 0;}
int main(int argc,char**argv){TEST(argc==3);setenv("VS_BANK_ROOT",argv[2],1);
 const mpc_engine_t*a=mpc_engine();void*d=a->create(argv[1]);TEST(d);
 TEST(wait_for(a,d,"browse_row1","Subfolder"));
 a->set_param(d,"browse_quick1","On");
 TEST(wait_for(a,d,"browse_path","Subfolder"));
 TEST(wait_for(a,d,"browse_row1","new.wav"));
 a->set_param(d,"slot","8");
 a->set_param(d,"browse_quick1","On");
 TEST(wait_for(a,d,"browse_status","Select Audition or Load"));
 a->set_param(d,"browse_load","On");
 TEST(wait_for(a,d,"browse_status","Loaded slot 8"));
 {int16_t audio[256];a->render(d,audio,128);}
 TEST(wait_for(a,d,"loaded_name","new.wav"));
 a->set_param(d,"browse_source","Recent");
 TEST(wait_for(a,d,"browse_source","Recent"));
 TEST(wait_for(a,d,"browse_row1","new.wav"));
 a->destroy(d);
 d=a->create(argv[1]);TEST(d);
 a->set_param(d,"browse_source","Recent");
 TEST(wait_for(a,d,"browse_row1","new.wav"));
 a->destroy(d);
 puts("PASS quick folder/selection and explicit load, async selected-slot handoff, recent file persisted across plugin instances");
 return 0;
}
