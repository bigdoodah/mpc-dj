/* Link with engine, raw_touch, scratch_midi and browser. The bridge is
 * included to inject a host press deterministically inside a render call. */
#define vs_render_float intercept_render
#include "../native/vst2_arm64_bridge.c"
#undef vs_render_float
#include <assert.h>
extern void vs_render_float(void*,float*,int);
static AEffect *effect;
static int offset,acks;
static intptr_t mock_host(AEffect *fx,int32_t op,int32_t i,intptr_t v,void *p,float x){
    (void)fx;(void)v;(void)p;
    if(op==0 && i==75 && x==0)acks++;
    return 1;
}
void intercept_render(void *deck,float *samples,int frames){
    vs_instance *s=instance(effect);
    if(offset==0){
        effect->setParameter(effect,75,1.f);
        effect->setParameter(effect,75,0.f);
        assert(atomic_load(&s->write_pos)==2);
    }else if(offset==64){
        assert(atomic_load(&s->read_pos)==2);
        assert(atomic_load(&s->pending_reset[75]));
        assert(atomic_load(&s->pending_pattern)==1);
    }
    assert(frames==64);
    vs_render_float(deck,samples,frames);
    offset+=frames;
}
int main(void){
    effect=VSTPluginMain(mock_host);
    assert(effect);
    float left[512],right[512],*out[]={left,right};
    effect->processReplacing(effect,NULL,out,512);
    assert(offset==512 && acks==1);
    effect->dispatcher(effect,1,0,0,NULL,0);
    puts("PASS touch press during 512-frame render applied by frame 64, one reset");
}
