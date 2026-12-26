#define main unused_midi_main
#include "test_touch_midi.c"
#undef main
#include "precision_wave.h"
static void run(Effect*e,int blocks){while(blocks--)pump(e);}
static void stroke(Effect*e,float x){e->set(e,VS_WAVE_TOUCH_X,x);run(e,8);}
static void start(Effect*e,float x){e->set(e,VS_WAVE_TOUCH_X,x);e->set(e,VS_WAVE_TOUCH_Y,.65f);run(e,8);}
static void end(Effect*e,int xfirst){
    if(xfirst){e->set(e,VS_WAVE_TOUCH_X,.5);run(e,1);e->set(e,VS_WAVE_TOUCH_Y,0);}
    else{e->set(e,VS_WAVE_TOUCH_Y,0);run(e,1);e->set(e,VS_WAVE_TOUCH_X,.5);}
    run(e,12);
}
static float pos(Effect*e){return e->get(e,151);}
int main(int argc,char**argv){
    T(argc==3);void*lib=dlopen(argv[1],RTLD_NOW);T(lib);
    Effect*(*factory)(Master)=dlsym(lib,"VSTPluginMain");T(factory);
    Effect*e=factory(host);T(e&&e->parameters==VS_WAVE_TOUCH_TOTAL&&e->version==2012);
    e->dispatch(e,0,0,0,NULL,0);wait_ms(180);run(e,12);
    T(e->dispatch(e,26,VS_WAVE_TOUCH_X,0,NULL,0)==0);
    T(e->dispatch(e,26,VS_WAVE_TOUCH_Y,0,NULL,0)==0);
    e->set(e,151,.43f);run(e,16);
    float a=pos(e);start(e,.25f);T(fabs(pos(e)-a)<.002);
    for(int i=1;i<=5;i++)stroke(e,.25f+i*.045f);
    float b=pos(e);printf("Forward %.5f -> %.5f\n",a,b);T(b>a+.025);
    for(int i=1;i<=5;i++)stroke(e,.475f-i*.04f);
    float c=pos(e);printf("Reverse %.5f -> %.5f\n",b,c);T(c<b-.02);
    run(e,80);float quiet=pos(e);run(e,40);T(fabs(pos(e)-quiet)<.001);
    end(e,1);T(fabs(pos(e)-quiet)<.003);
    T(e->get(e,2)<.5f);
    /* No seek on tap, and either reset ordering is safe. */
    a=pos(e);start(e,.83f);run(e,20);end(e,0);T(fabs(pos(e)-a)<.002);
    /* Existing platter can take ownership of the deck, with no hidden wave motion. */
    start(e,.35f);stroke(e,.40f);end(e,1);run(e,220);
    e->set(e,151,.45f);run(e,8);xy(e,.15);run(e,8);a=pos(e);
    xy(e,.4);run(e,8);xy(e,.65);run(e,8);T(fabs(pos(e)-a)>.009);
    e->set(e,48,.5);e->set(e,49,.5);run(e,8);
    /* Running motor is held under the finger, then resumes on lift. */
    e->set(e,36,1);run(e,40);start(e,.35f);run(e,40);a=pos(e);run(e,50);T(fabs(pos(e)-a)<.003);
    end(e,1);a=pos(e);run(e,100);T(pos(e)>a+.02);
    e->set(e,37,1);run(e,20);
    /* Fader remains independently controlled, and no accidental motor toggles. */
    e->set(e,7,.3);run(e,8);start(e,.2f);stroke(e,.27f);end(e,0);
    T(fabs(e->get(e,7)-.3f)<.002&&e->get(e,2)<.5f);
    wait_ms(180);e->dispatch(e,1,0,0,NULL,0);
    FILE*f=fopen(argv[2],"rb");T(f);unsigned char m[3];int grabs=0,lifts=0,forward=0,reverse=0,motor=0;
    while(fread(m,1,3,f)==3){T(m[0]==0xbf);if(m[1]==VS_CC_GRAB){if(m[2]>=64)grabs++;else lifts++;}
      if(m[1]==VS_CC_RATE_HI){if(m[2]>65)forward++;if(m[2]<62)reverse++;}
      if(m[1]==VS_CC_MOTOR&&(m[2]==126||m[2]==1))motor++;
    }fclose(f);
    printf("MIDI grabs %d lifts %d forward %d reverse %d transport %d\n",grabs,lifts,forward,reverse,motor);
    T(grabs>=5&&grabs==lifts&&forward&&reverse&&motor==2);
    puts("PASS relative scratch both directions, tap/no seek, split lift, platter, motor hold/resume, independent fader and existing MIDI scratch events");
    dlclose(lib);
}
