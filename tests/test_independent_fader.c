#define main old_suite
#include "test_touch_midi.c"
#undef main
#include "five_index.h"

static Effect* (*make)(Master);
static const char *logfile;
static unsigned char logdata[2048][3];

static Effect *open_case(int rate) {
    Effect *e=make(host);
    T(e && e->version==2012 && e->id==0x566e5254 && e->parameters==3403);
    e->dispatch(e,0,0,0,NULL,0);
    e->dispatch(e,10,0,0,NULL,rate);
    wait_ms(180);
    pump(e);
    return e;
}
static int capture(Effect *e) {
    wait_ms(130);
    e->dispatch(e,1,0,0,NULL,0);
    FILE *f=fopen(logfile,"rb"); T(f);
    int n=fread(logdata,1,sizeof logdata,f);
    T(n%3==0 && feof(f)); fclose(f);
    for(int i=0;i<n/3;i++) T(logdata[i][0]==0xbf);
    return n/3;
}
static double energy(Effect *e) {
    float l[128],r[128],*out[]={l,r};
    double x=0.;
    for(int i=0;i<12;i++)pump(e);
    e->render(e,NULL,out,128);
    for(int i=0;i<128;i++)x+=fabs(l[i])+fabs(r[i]);
    return x;
}
static void message(Effect *e,int status,int num,int value) {
    unsigned char m[]={(unsigned char)status,(unsigned char)num,(unsigned char)value};
    cc(e,m);pump(e);
}
static void expect_pos(Effect *e,int value) {
    float actual=e->get(e,7);
    if(fabsf(actual-value/127.f)>.001f)fprintf(stderr,"position %f expected %d/127\n",actual,value);
    T(fabsf(actual-value/127.f)<.001f);
}
static void independent(int rate) {
    Effect *e=open_case(rate);
    T(e->get(e,2)<.5f);
    for(int k=0;k<5;k++){
        e->set(e,7,k*.25f);pump(e);
        e->set(e,7,k*.25f);pump(e);
        if(k==1){e->set(e,7,.2501f);pump(e);}
        T(e->get(e,2)<.5f);
    }
    e->set(e,7,0);e->set(e,7,1);pump(e);
    e->set(e,36,1);pump(e);
    T(energy(e)>1.);
    e->set(e,7,0);pump(e);T(energy(e)<.001);
    e->set(e,7,1);pump(e);T(energy(e)>1.);
    T(e->get(e,2)>.5f);
    e->set(e,37,1);pump(e);
    int n=capture(e);
    const int expected[]={0,32,64,95,127,0,127,126,0,127,1};
    T(n==11);
    for(int j=0;j<n;j++){
        T(logdata[j][1]==((j==7||j==10)?109:110));
        T(logdata[j][2]==expected[j]);
    }
    printf("PASS %d Hz: exact channel 16 fader sequence stopped and playing, same-block cuts, no extra grabs or transport\n",rate);
    e=open_case(rate);
    for(int j=0;j<n;j++){
        cc(e,logdata[j]);pump(e);
        if(j<=6)T(e->get(e,2)<.5f);
        if(logdata[j][1]==110)expect_pos(e,expected[j]);
        if(j==8)T(energy(e)<.001);
        if(j==9)T(energy(e)>1.);
    }
    T(e->get(e,2)<.5f);
    T(capture(e)==0);
    puts("PASS exact captured MIDI played back without re-transmission, with correct audible cuts");
}
static void modwheel(int rate) {
    Effect *e=open_case(rate);
    e->set(e,96,1);pump(e);T(e->get(e,96)>.99f);
    message(e,0xbf,109,126);
    message(e,0xb0,1,0);expect_pos(e,0);T(energy(e)<.001);
    message(e,0xb0,1,127);expect_pos(e,127);T(energy(e)>1.);
    e->set(e,9,1);pump(e);T(energy(e)<.001);
    message(e,0xb0,1,0);expect_pos(e,0);T(energy(e)>1.);
    e->set(e,9,0);e->set(e,8,1);
    message(e,0xb0,1,64);expect_pos(e,64);T(energy(e)>1.);
    T(e->get(e,2)>.5f);
    message(e,0xbf,109,1);
    void *chunk=NULL;
    intptr_t len=e->dispatch(e,23,0,0,&chunk,0);T(len>0&&chunk);
    void *saved=malloc(len);T(saved);memcpy(saved,chunk,len);
    message(e,0xb0,1,2);expect_pos(e,2);
    e->set(e,96,0);e->set(e,247,.8f);pump(e);
    T(e->dispatch(e,24,0,len,saved,0)==1);free(saved);pump(e);
    expect_pos(e,64);T(e->get(e,96)>.99f);
    message(e,0xb0,1,53);expect_pos(e,53);
    T(capture(e)==0);
    puts("PASS CC1 controls fader, reversed endpoints, smooth curve, saved assignment and position, no MIDI echo on wheel or reload");
}
static void combined(int rate) {
    Effect *e=open_case(rate);
    xy(e,.2);e->set(e,7,0);pump(e);
    xy(e,.37);e->set(e,7,.5);pump(e);
    e->set(e,48,.5);e->set(e,49,.5);e->set(e,7,1);pump(e);
    message(e,0xbf,110,0);expect_pos(e,0);
    for(int j=0;j<25;j++)pump(e);
    int count=capture(e),grabs=0,lifts=0,moves=0;
    int expected[]={0,64,127};
    for(int j=0;j<count;j++){
        if(logdata[j][1]==108){if(logdata[j][2])grabs++;else lifts++;}
        if(logdata[j][1]==110)T(moves<3 && logdata[j][2]==expected[moves++]);
    }
    T(grabs==1&&lifts==1&&moves==3);
    puts("PASS one grab, three fader moves, one lift, no duplicated fader messages or post-lift echo");
}
static void overdub(int rate) {
    /* A fader take played under a live scratch should still cut the
       deck. The scratch take should contain only platter messages. */
    Effect *e=open_case(rate);
    e->set(e,96,1);
    xy(e,.2);pump(e);
    message(e,0xbf,110,0);expect_pos(e,0);
    for(int k=1;k<6;k++){xy(e,.2+k*.08);for(int j=0;j<7;j++)pump(e);}
    expect_pos(e,0);
    message(e,0xbf,110,127);expect_pos(e,127);
    message(e,0xb0,1,70);expect_pos(e,70);
    for(int j=0;j<10;j++)pump(e);
    e->set(e,48,.5);e->set(e,49,.5);pump(e);
    int count=capture(e),grabs=0,lifts=0;
    for(int j=0;j<count;j++){
        T(logdata[j][1]!=110);
        if(logdata[j][1]==108){if(logdata[j][2])grabs++;else lifts++;}
    }
    T(grabs==1 && lifts==1);
    /* Now overdub the fader onto exactly that platter take. Neither
       replayed grabs nor their releases may reset the new position. */
    e=open_case(rate);
    e->set(e,7,0);pump(e);expect_pos(e,0);
    int moved=0;
    for(int j=0;j<count;j++){
        cc(e,logdata[j]);pump(e);
        expect_pos(e,moved?127:0);
        if(logdata[j][1]==108 && logdata[j][2]){
            e->set(e,7,1);pump(e);moved=1;
        }
    }
    expect_pos(e,127);
    T(capture(e)==2);
    T(logdata[0][1]==110 && logdata[0][2]==0);
    T(logdata[1][1]==110 && logdata[1][2]==127);
    puts("PASS both overdub orders, independent grab/CC110, CC1 under a live hand, no resets or MIDI echo");
}
static void sweep(int rate) {
    Effect *e=open_case(rate);
    for(int k=0;k<128;k++){ e->set(e,7,k/127.f);pump(e); }
    T(capture(e)==128);
    for(int k=0;k<128;k++)T(logdata[k][1]==110&&logdata[k][2]==k);
    puts("PASS full CC110 sweep, all 128 positions in order and no unrelated messages");
}
#include "independent_pitch.h"
#include "bend_wheel.h"
#include "strip_test.h"
#include "strip_interpolation.h"
int main(int argc,char **argv){
    T(argc==3);logfile=argv[2];void *lib=dlopen(argv[1],RTLD_NOW);T(lib);
    make=dlsym(lib,"VSTPluginMain");T(make);
    for(int i=0;i<2;i++){
        int rate=i?48000:44100;
        strip_signal(rate,1);strip_signal(rate,2);strip_retarget(rate);
        strip_test(rate);
        bend_positions(rate);bend_audio(rate);bend_overdub(rate);
        record_pitch(rate);pitch_overdub(rate);
        independent(rate);modwheel(rate);combined(rate);overdub(rate);sweep(rate);
    }
    dlclose(lib);
    return 0;
}
