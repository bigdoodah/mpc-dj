/* Link as for test_touch_slice.c. Echo every display write to test isolation. */
#include "../native/vst2_arm64_bridge.c"
#include <assert.h>
static int frames,manual_writes;
static float cap=-1;
static intptr_t host(AEffect*f,int32_t op,int32_t i,intptr_t v,void*p,float x){
    (void)v;(void)p;
    if(!op&&i==247){cap=x;frames++;f->setParameter(f,i,1.f-x);}
    if(!op&&i==7)manual_writes++;
    return 1;
}
static double pump(AEffect*f,int n){
    float l[256],r[256],*channels[]={l,r};
    f->processReplacing(f,NULL,channels,n);
    double energy=0;
    for(int i=0;i<n;i++)energy+=fabs(l[i])+fabs(r[i]);
    /* Host notifications may trail the audio for one display interval.
       Gate transitions are still checked synchronously below. */
    static int lag;
    if(fabsf(f->getParameter(f,247)-cap)>=.0051f){
        lag+=n;assert(lag<735);
    }else lag=0;
    return energy;
}
int main(void){
    AEffect*f=VSTPluginMain(host);assert(f&&f->numParams==3403);
    assert(!f->dispatcher(f,26,247,0,NULL,0));
    f->setParameter(f,7,.76f);
    int presets=0,cutting=0;
    for(int i=0;i<VS_PARAM_COUNT;i++){
        if(strncmp(param(i)->key,"pattern_tap",11)||i==74)continue;
        f->setParameter(f,i,1);
        int closed=0,opened=0;
        for(int k=0;k<7600;k++){
            pump(f,128);
            assert(fabsf(f->getParameter(f,7)-.76f)<.001f);
            if(cap<.01f)closed++;else if(fabsf(cap-.76f)<.001f)opened++;
            char name[64];get_string_locked(instance(f),"active_gesture",name,sizeof name);
            if(!strcmp(name,"Manual"))break;
        }
        if(!opened||fabsf(cap-.76f)>=.001f)printf("failed %d %d %d %.3f\n",i,opened,closed,cap);
        assert(opened&&fabsf(cap-.76f)<.001f);
        if(closed)cutting++;
        presets++;
    }
    printf("Tracked %d presets, %d with cuts, %d display updates\n",presets,cutting,frames);
    assert(presets==87&&cutting>77&&!manual_writes);
    f->setParameter(f,9,1);f->setParameter(f,139,1);pump(f,128);assert(cap>.99f);
    f->setParameter(f,7,.32f);f->setParameter(f,139,0);pump(f,128);assert(fabsf(cap-.32f)<.001f);
    f->setParameter(f,9,0);f->setParameter(f,7,1);f->setParameter(f,36,1);
    for(int i=0;i<50;i++)pump(f,128);
    assert(pump(f,19)>0.);assert(cap>.99f);
    f->setParameter(f,7,0);pump(f,16);assert(pump(f,64)==0.);
    f->setParameter(f,7,1);assert(pump(f,16)>0.);
    for(int i=0;i<8;i++)pump(f,128);
    assert(cap>.99f);
    f->dispatcher(f,1,0,0,NULL,0);
    puts("PASS reversed cut, manual takeover, no echo writes, silence after 16 frames");
}
