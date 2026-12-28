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
static void pitch_pressure(void){
 AEffect *f=VSTPluginMain(host);assert(f);
 vs_instance *s=instance(f);VSMidiOut*m=&s->midi_out;
 atomic_store(&m->ready,1);
 for(unsigned i=0;i<16384;i++){
    float pct=pitch_percent(i);
    assert(pitch_code(pct)==i);
    unsigned h=atomic_load(&m->head);
    f->setParameter(f,4,.5f+pct/40.f);
    assert(atomic_load(&m->head)-h==2);
    assert(m->queue[h%VS_MIDI_Q][0]==26 && m->queue[h%VS_MIDI_Q][1]==i/128);
    assert(m->queue[(h+1)%VS_MIDI_Q][0]==58 && m->queue[(h+1)%VS_MIDI_Q][1]==i%128);
    atomic_store(&m->tail,h+2);
 }
 /* One free normal slot cannot split a pair. Retain the last live
    position, or supersede it with a reset before the queue drains. */
 uint8_t filler[]={104,64};
 for(unsigned j=0;j<VS_MIDI_Q-VS_RELEASE_SLOTS-1;j++)assert(vs_midi_out(m,filler,1));
 unsigned h=atomic_load(&m->head);
 f->setParameter(f,4,.6f);f->setParameter(f,4,.4f);pump(f);
 assert(atomic_load(&m->head)==h&&s->pitch_pending==2);
 atomic_fetch_add(&m->tail,1);pump(f);
 assert(atomic_load(&m->head)==h+2&&!s->pitch_pending);
 assert(m->queue[h%VS_MIDI_Q][1]==48&&m->queue[(h+1)%VS_MIDI_Q][1]==0);
 f->setParameter(f,4,.7f);f->setParameter(f,30,1);pump(f);
 assert(s->pitch_pending==1);
 atomic_fetch_add(&m->tail,1);pump(f);pump(f);
 assert(!s->pitch_pending&&atomic_load(&m->head)==h+3);
 assert(m->queue[(h+2)%VS_MIDI_Q][0]==118&&(m->queue[(h+2)%VS_MIDI_Q][1]&63)==60);
 assert(f->getParameter(f,4)==.5f);
 atomic_store(&m->tail,h+3);
 auto_notify=s;f->setParameter(f,4,.6f);auto_notify=NULL;
 assert(f->getParameter(f,4)==.5f&&atomic_load(&m->head)==h+3);
 DJMessage q={16,DJ_CC,8,0,128};assert(dj_bind(dj_active(s),DJ_FADER,&q)==1);
 send3(f,0xbf,8,0);pump(f);
 assert(f->getParameter(f,7)==0 && f->getParameter(f,4)==.5f);
 send3(f,0xbf,26,48);send3(f,0xbf,58,0);pump(f);
 assert(f->getParameter(f,7)==0&&fabs(f->getParameter(f,4)-.4)<.0001);
 f->dispatcher(f,1,0,0,NULL,0);
 puts("PASS all 16384 pitch codes, queue saturation, final pitch and reset, host echo, mapped CC8 separation");
}
static void bend_pressure(void){
 AEffect *f=VSTPluginMain(host);assert(f);
 vs_instance *s=instance(f);VSMidiOut*m=&s->midi_out;
 atomic_store(&m->ready,1);
 f->setParameter(f,DJ_BEND_MODE,.5f);f->setParameter(f,29,1);
 for(int i=0;i<16384;i++){
    unsigned char b[]={0xe0,i&127,i>>7};
    s->api->midi(s->deck,b,3);
    float value=f->getParameter(f,4)*40.f-20.f;
    assert(fabsf(value-pitch_percent(i))<.0051f);
 }
 assert(atomic_load(&m->head)==0);
 f->setParameter(f,DJ_BEND_MODE,1);
 f->setParameter(f,4,.575f);
 send3(f,0xe0,127,127);pump(f);assert(fabsf(f->getParameter(f,4)-.625f)<.0001f);
 for(int i=0;i<700;i++)send3(f,0xe0,i&127,99);
 send3(f,0xe0,0,64);pump(f);assert(fabsf(f->getParameter(f,4)-.575f)<.0001f);
 /* An explicit controller mapping still owns only its source channel. */
 DJMessage q={2,DJ_BEND,0,0,16384};assert(dj_bind(dj_active(s),DJ_FADER,&q)==1);
 send3(f,0xe1,0,0);pump(f);assert(f->getParameter(f,7)==0);
 assert(fabsf(f->getParameter(f,4)-.575f)<.0001f);
 send3(f,0xe0,0,0);pump(f);assert(f->getParameter(f,7)==0);
 assert(fabsf(f->getParameter(f,4)-.525f)<.0001f);
 f->setParameter(f,DJ_FOLLOW,0);five_transport(s->deck,1,1,85,0,0);
 five_transport(s->deck,1,0,85,0,0);
 assert(fabsf(f->getParameter(f,4)-.575f)<.0001f);
 f->dispatcher(f,1,0,0,NULL,0);
 puts("PASS pitch bend all 16384 input values, saturated return, channel-specific MIDI Learn and Follow Off stop");
}
int main(void){
 bend_pressure();
 pitch_pressure();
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
