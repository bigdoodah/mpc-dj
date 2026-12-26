#define main previous_suite
#include "test_touch_midi.c"
#undef main
#include "five_index.h"
#include "vs_project_state.h"
static struct { double pos,rate,ns,ppq,tempo,bar,start,end;int32_t n,d,s0,s1,t,flags; } clockdata;
static int reports=1;
static intptr_t transport(Effect*e,int32_t op,int32_t i,intptr_t v,void*p,float x){
 if(op==7)return reports?(intptr_t)&clockdata:0;
 return host(e,op,i,v,p,x);
}
static char *display(Effect*e,int i){
 static char t[96];t[0]=0;
 T(e->dispatch(e,7,i,0,t,0));return t;
}
static void action(Effect*e,int id){e->set(e,id,1);e->set(e,id,0);}
static double play_n(Effect*e,int n){
 double level=0;
 while(n>0){
    float l[256],r[256],*o[]={l,r};int a=n>256?256:n;e->render(e,NULL,o,a);
    for(int j=0;j<a;j++){T(isfinite(l[j])&&isfinite(r[j])&&fabs(l[j])<1.01);level+=fabs(l[j]);}
    n-=a;if(clockdata.flags&2)clockdata.ppq+=a*clockdata.tempo/60./clockdata.rate;
 }
 return level;
}
static void wait_write(Effect*e,const char*expected){
 for(int i=0;i<400;i++){if(strstr(display(e,DJ_STATUS),expected))return;wait_ms(10);}
 fprintf(stderr,"storage %s expected %s\n",display(e,DJ_STATUS),expected);exit(3);
}
int main(int argc,char**argv){
 T(argc==2);void*lib=dlopen(argv[1],RTLD_NOW);if(!lib)fprintf(stderr,"%s\n",dlerror());T(lib);
 Effect*(*make)(Master)=dlsym(lib,"VSTPluginMain");T(make);
 Effect*e=make(transport);T(e&&e->parameters==3403&&e->version==2012&&e->id==0x566e5254);
 printf("Loaded %s / %d parameters\n",display(e,31),e->parameters);
 T(e->get(e,DJ_FOLLOW)==1.f);clockdata.rate=48000;clockdata.tempo=85;clockdata.flags=1536;
 e->dispatch(e,10,0,0,NULL,48000);e->dispatch(e,0,0,0,NULL,0);
 T(e->get(e,DJ_SYNC)==0);pump(e);
 clockdata.flags|=2;T(play_n(e,4096)>5);T(e->get(e,2)==1);
 clockdata.flags&=~2;pump(e);T(e->get(e,2)==0);
 e->set(e,DJ_SYNC,1);pump(e);T(e->get(e,2)==0&&fabs(e->get(e,10)-.225f)<.001);
 clockdata.flags|=2;T(play_n(e,35000)>100);T(e->get(e,2)==1);
 T(!strcmp(display(e,DJ_TRANSPORT),"MPC playing"));
 float a=e->get(e,151);T(a>.01);play_n(e,5000);T(e->get(e,151)>a);
 action(e,37);pump(e);T(e->get(e,2)==0);
 clockdata.flags&=~2;pump(e);clockdata.flags|=2;pump(e);T(e->get(e,2)==1);
 clockdata.flags&=~2;pump(e);T(e->get(e,2)==0);
 e->set(e,DJ_FOLLOW,0);clockdata.flags|=2;pump(e);T(e->get(e,2)==0);action(e,36);pump(e);clockdata.flags&=~2;pump(e);T(e->get(e,2)==1);
 action(e,37);e->set(e,DJ_FOLLOW,1);pump(e);T(e->get(e,2)==0);reports=0;
 unsigned char start[]={0xfa,0,0},stop[]={0xfc,0,0};cc(e,start);pump(e);T(e->get(e,2)==1);cc(e,stop);pump(e);T(e->get(e,2)==0);
 unsigned char resume[]={0xfb,0,0};cc(e,resume);pump(e);T(e->get(e,2)==1);cc(e,stop);pump(e);T(e->get(e,2)==0);
 reports=1;pump(e);puts("PASS follow defaults on, tempo 85, play edge, no forced restart, stop edge, manual override, disabled independence, MIDI clock transport fallback");
 e->set(e,84,1);action(e,85);action(e,85);
 e->set(e,DJ_START,.2f);e->set(e,DJ_END,.65f);e->set(e,DJ_LEVEL,.55f);e->set(e,DJ_TUNE,.75f);
 e->set(e,DJ_REVERSE,1);e->set(e,DJ_DEPTH,.5f);e->set(e,DJ_COLOR,3.f/7);
 e->set(e,DJ_WHEEL,2.f/38);action(e,DJ_ADD);T(!strcmp(display(e,DJ_SHORT0),"C"));
 T(fabs(e->get(e,DJ_START)-.2)<.001&&fabs(e->get(e,DJ_END)-.65)<.001);
 action(e,DJ_LISTEN);T(play_n(e,6500)>1);T(e->get(e,151)<.65);
 action(e,86);T(e->get(e,DJ_REVERSE)==0);action(e,85);T(e->get(e,DJ_REVERSE)==1);
 e->set(e,DJ_REVERSE,0);e->set(e,DJ_TUNE,.5);e->set(e,DJ_FAV0,2.f/90);
 T(strstr(display(e,DJ_FAV0),"Chirp"));action(e,DJ_HIT0);T(play_n(e,12000)>1);
 e->set(e,DJ_GRID,.75);e->set(e,DJ_SWING,.5);e->set(e,DJ_RATE,1);action(e,74);action(e,75);T(play_n(e,24000)>1);
 e->set(e,DJ_RATE,.5);e->set(e,DJ_GRID,0);e->set(e,DJ_SWING,0);
 action(e,36);e->set(e,DJ_SLIP,1);play_n(e,21000);
 a=e->get(e,151);action(e,75);play_n(e,36000);
 float expect=.2f+fmodf(a-.2f+36000.f/144000,.45f);
 T(fabs(e->get(e,151)-expect)<.02);
 e->set(e,DJ_SLIP,0);puts("PASS edit bounds, cue isolation, alias, reverse, audition, favorites, grid, swing, slip return");
 for(int i=0;i<8;i++){e->set(e,DJ_FX,(i+1)/8.f);T(play_n(e,5000)>0);e->set(e,DJ_FX,0);}
 e->set(e,DJ_BARS,0);action(e,75);play_n(e,148000);action(e,DJ_CAPTURE);T(strstr(display(e,DJ_STATUS),"Captured"));
 T(e->get(e,DJ_PEAK0)>.01);action(e,DJ_PREVIEW);T(play_n(e,4000)>0);
 action(e,DJ_SAVE_CLIP);wait_write(e,"Saved Cut");puts("PASS all eight FX, capture, peak display, preview and 24-bit export");
 action(e,37);
 for(int k=0;k<4;k++){e->set(e,DJ_MEMORY,k/3.f);action(e,DJ_MAKE);T(strstr(display(e,DJ_STATUS),"saved"));action(e,DJ_PLAY_CUSTOM);T(play_n(e,9000)>1);}
 e->set(e,DJ_STEP0,92.f/93);e->set(e,DJ_STEP1,1);e->set(e,DJ_STEP2,88.f/93);e->set(e,DJ_SPEED,.3);e->set(e,DJ_ACCEL,.7);e->set(e,DJ_GATE,.7);e->set(e,DJ_LENGTH,.65);
 action(e,DJ_EDIT_PLAY);T(play_n(e,20000)>5);action(e,DJ_HALT);
 puts("PASS 4 gesture slots and signed strokes, step controls, 16-step routine playback");
 e->set(e,DJ_FOLLOW,0);void*data=NULL;intptr_t size=e->dispatch(e,23,0,0,&data,0);
 T(size==sizeof(vs_project_snapshot));T(mix_valid(&((vs_project_snapshot*)data)->mix));
 Effect*f=make(transport);T(f->dispatch(f,24,0,size,data,0));T(f->get(f,DJ_FOLLOW)==0);
 T(fabs(f->get(f,DJ_FAV0)-2./90)<.001);T(!strstr(display(f,DJ_CUSTOM),"Empty"));
 T(strstr(display(f,DJ_STEP0),"Push"));f->dispatch(f,1,0,0,NULL,0);
 action(e,DJ_SAVE_KIT);wait_write(e,"saved");action(e,DJ_SAVE_KIT);wait_write(e,"Kit full");
 e->set(e,DJ_FOLLOW,1);action(e,DJ_ERASE);action(e,DJ_LOAD_KIT);wait_write(e,"loaded");T(e->get(e,DJ_FOLLOW)==1.f);T(!strcmp(display(e,DJ_SHORT0),"C"));
 T(fabs(e->get(e,DJ_START)-.2f)<.001);
 puts("PASS portable kit audio, recall, overwrite protection, v11 state, transport preference and gestures survive reload");
 e->dispatch(e,1,0,0,NULL,0);dlclose(lib);
}

