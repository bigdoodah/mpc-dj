#include "../native/vst2_arm64_bridge.c"
#include <assert.h>
static unsigned updates;
static float shown;
static intptr_t host(AEffect*f,int32_t op,int32_t i,intptr_t v,void*p,float x){
 (void)v;(void)p;
 if(!op&&i==247){updates++;shown=x;f->setParameter(f,247,1-x);}
 return 1;
}
static double pump(AEffect*f){
 float l[64],r[64],*o[]={l,r};f->processReplacing(f,NULL,o,64);
 double sum=0;for(int i=0;i<64;i++)sum+=fabs(l[i])+fabs(r[i]);return sum;
}
static void send3(AEffect*f,int status,int a,int b){
 struct {int32_t type,size,offset,reserved[3]; unsigned char data[8];} m={1,32,0,{0},{status,a,b}};
 struct {int32_t count,pad;intptr_t res;void*ptr;} e={1,0,0,&m};
 assert(f->dispatcher(f,25,0,0,&e,0));
}
int main(void){
 AEffect*f=VSTPluginMain(host);
 f->dispatcher(f,10,0,0,NULL,48000);
 for(int k=0;k<7500;k++){f->setParameter(f,7,(k%101)*.01f);pump(f);}
 printf("Display notifications in 10s: %u\n",updates);
 unsigned calls=updates;
 f->setParameter(f,36,1);
 send3(f,0xbf,119,127);pump(f);pump(f);
 for(int k=0;k<256;k++)send3(f,0xbf,110,k%128);
 send3(f,0xbf,119,0);
 pump(f);f->setParameter(f,7,1);
 for(int j=0;j<20;j++)pump(f);
 double energy=pump(f);
 printf("After burst: manual %.2f, shown %.2f, energy %.3f\n",f->getParameter(f,7),shown,energy);
 assert(shown>.99f&&energy>0.01);
 assert(calls<=601);
 for(int physical=0;physical<2;physical++){
    send3(f,physical?0x90:0xbf,physical?45:119,127);pump(f);pump(f);
    assert(shown==0.f);
    for(int j=0;j<800;j++)send3(f,0xb0,31,j%128);
    send3(f,physical?0x80:0xbf,physical?45:119,0);
    pump(f);pump(f);assert(shown==1.f&&pump(f)>0.01);
 }
 send3(f,0xbf,119,127);pump(f);
 f->setParameter(f,37,1);pump(f);
 f->setParameter(f,36,1);for(int k=0;k<10;k++)pump(f);
 assert(shown==1.f&&pump(f)>0.01);
 send3(f,0x90,45,127);pump(f);send3(f,0xb0,123,0);pump(f);assert(shown==1.f);
 f->setParameter(f,7,0);pump(f);assert(pump(f)==0);
 f->setParameter(f,7,1);pump(f);assert(pump(f)>0.01);
 VSMidiOut out={0};atomic_init(&out.ready,1);
 unsigned char msg[]={119,127};
 for(unsigned i=0;i<VS_MIDI_Q-VS_RELEASE_SLOTS;i++)assert(vs_midi_out(&out,msg,1));
 assert(!vs_midi_out(&out,msg,1));msg[1]=0;assert(vs_midi_out(&out,msg,1));
 assert(out.queue[VS_MIDI_Q-VS_RELEASE_SLOTS][0]==119&&out.queue[VS_MIDI_Q-VS_RELEASE_SLOTS][1]==0);
 f->dispatcher(f,1,0,0,NULL,0);
 puts("PASS MIDI pressure, physical and touchscreen cut releases, STOP, all notes off, output reserve");
 return 0;
}
