#define main fader_test
#include "test_fader_stress.c"
#undef main
static int grip(AEffect*f){
 char b[32];get_string_locked(instance(f),"debug_grip",b,sizeof b);return atoi(b);
}
static double play(AEffect*f,int frames){
 float l[1026],r[1026],*o[]={l,r};
 l[frames]=r[frames]=42;
 f->processReplacing(f,NULL,o,frames);
 assert(l[frames]==42&&r[frames]==42);
 double sum=0;
 for(int i=0;i<frames;i++){assert(isfinite(l[i])&&isfinite(r[i]));sum+=fabs(l[i])+fabs(r[i]);}
 return sum;
}
static void live(int rate){
 AEffect*f=VSTPluginMain(host);vs_instance*s=instance(f);
 f->dispatcher(f,10,0,0,NULL,rate);
 double t=400,maxerr=0;int silent=0,stuck=0;
 for(int n=0;n<5000;n++){
    int raw=n%2, size=(int[]){64,128,255,256,512,1024}[n%6];
    f->setParameter(f,n%4<2?36:37,1);
    f->setParameter(f,151,.5f);f->setParameter(f,7,1);
    play(f,32);
    double a=(n%12)*.53,total=0;
    for(int i=0;i<13;i++){
        a+=(i/4%2?-1:1)*(.025+.007*(n%8));
        double x=.5+.39*cos(a),y=.5+.39*sin(a);
        if(raw)vs_raw_platter(s->deck,i?VS_RT_MOVE:VS_RT_DOWN,x,y,t);
        else {f->setParameter(f,48,x);f->setParameter(f,49,y);}
        if(i==6||i==8)f->setParameter(f,139,i==6);
        if(i==4||i==5)f->setParameter(f,7,i==4?0:1);
        double h=f->getParameter(f,151),p=vs_record_phase(s->deck);
        total+=play(f,size);t+=(double)size/rate;
        double dist=(f->getParameter(f,151)-h)*132299./44100.*5./9.;
        double err=fabs(remainder(vs_record_phase(s->deck)-p-dist,1.));
        if(err>maxerr)maxerr=err;
    }
    if(total<1.e-5)silent++;
    if(raw)vs_raw_platter(s->deck,n%11?VS_RT_UP:VS_RT_CANCEL,.5,.5,t);
    else {f->setParameter(f,48,.5);f->setParameter(f,49,.5);}
    play(f,64);t+=96./rate;
    if(grip(f))stuck++;
    if(n%10==0){f->setParameter(f,236,1);play(f,256);f->setParameter(f,74,1);play(f,32);}
 }
 printf("%d Hz 5000 grabs: %d silent strokes, %d stuck releases, worst phase error %.8f turns\n",rate,silent,stuck,maxerr);
 assert(!silent&&!stuck&&maxerr<.00001);
 f->dispatcher(f,1,0,0,NULL,0);
}
static void pressure(void){
 AEffect*f=VSTPluginMain(host);vs_instance*s=instance(f);
 send3(f,191,102,64);send3(f,191,103,0);send3(f,191,108,127);pump(f);assert(grip(f));
 for(int i=0;i<800;i++)send3(f,191,104+i%2,i%128);
 send3(f,191,108,0);pump(f);
 printf("MIDI grip after overloaded release: %d\n",grip(f));
 int stuck=grip(f);
 VSMidiOut*m=&s->midi_out;atomic_store(&m->ready,1);
 unsigned char msg[]={104,63};
 for(int i=0;i<510;i++)assert(vs_midi_out(m,msg,1));
 VSAutoOut end={0};end.mask=VS_AUTO_BIT(VS_AUTO_GRAB)|VS_AUTO_BIT(VS_AUTO_LIFT)|VS_AUTO_BIT(VS_AUTO_FADER);
 send_motion(s,&end);unsigned h=atomic_load(&m->head);
 int lift=m->queue[(h-1)%VS_MIDI_Q][0]==108&&m->queue[(h-1)%VS_MIDI_Q][1]==0;
 printf("Capture lift delivered with 510 queued CCs: %d\n",lift);
 assert(!stuck&&lift);
 atomic_store(&m->head,UINT32_MAX-317u); /* exercise counter wrap */
 for(int order=0;order<2;order++)for(int k=0;k<1000;k++){
    unsigned start=atomic_load(&m->head);atomic_store(&m->tail,start);
    for(unsigned i=0;i<VS_MIDI_Q-VS_RELEASE_SLOTS;i++)assert(vs_midi_out(m,msg,1));
    assert(!vs_midi_out(m,msg,1));
    unsigned char up[]={119,0};
    if(order)assert(vs_midi_out(m,up,1));
    send_motion(s,&end);
    if(!order)assert(vs_midi_out(m,up,1));
    assert(atomic_load(&m->head)-start==VS_MIDI_Q);
    unsigned j=(start+VS_MIDI_Q-VS_RELEASE_SLOTS+order)%VS_MIDI_Q;
    assert(m->queue[j][0]==106&&m->queue[(j+1)%VS_MIDI_Q][0]==107);
    assert(m->queue[(j+2)%VS_MIDI_Q][0]==110&&m->queue[(j+3)%VS_MIDI_Q][0]==108);
    assert(m->queue[(start+VS_MIDI_Q-VS_RELEASE_SLOTS+(order?0:4))%VS_MIDI_Q][0]==119);
 }
 puts("PASS 2000 full output queues, both release orders");
 f->dispatcher(f,1,0,0,NULL,0);
}
int main(int argc,char**argv){
 (void)argv;if(argc==1){live(44100);live(48000);}pressure();return 0;
}
