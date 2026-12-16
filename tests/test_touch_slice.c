/* Link with engine, raw_touch, scratch_midi and browser. The bridge is
 * included to inject a host press deterministically inside a render call. */
#define vs_render_float intercept_render
#include "../native/vst2_arm64_bridge.c"
#undef vs_render_float
#include <assert.h>
extern void vs_render_float(void*,float*,int);
static AEffect *effect;
static int offset,acks,total;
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
        VSRawPoint down={.kind=VS_RT_DOWN,.t=vs_rt_now(),.x=.35,.y=.4};
        raw_input(s,&down);
        assert(atomic_load(&s->write_pos)==3);
        assert(!s->raw.route.down);
    }else if(offset==16){
        assert(atomic_load(&s->read_pos)==3);
        assert(s->raw.route.down&&!s->raw.route.owned);
        assert(atomic_load(&s->pending_reset[75]));
        assert(atomic_load(&s->pending_pattern)==1);
    }
    assert(frames==(total-offset>16?16:total-offset));
    vs_render_float(deck,samples,frames);
    offset+=frames;
}
int main(void){
    const int sizes[]={1,15,16,17,18,19,31,32,36,37,64,96,127,128,256,511,512,1024};
    for(unsigned i=0;i<sizeof sizes/sizeof sizes[0];i++){
        total=sizes[i];offset=acks=0;
        effect=VSTPluginMain(mock_host);
        assert(effect);
        float left[1025],right[1025],*out[]={left,right};
        left[total]=right[total]=99.f;
        effect->processReplacing(effect,NULL,out,total);
        assert(offset==total && acks==1);
        assert(left[total]==99.f&&right[total]==99.f);
        assert(atomic_load(&instance(effect)->read_pos)==3);
        effect->dispatcher(effect,1,0,0,NULL,0);
    }
    puts("PASS 18 buffer sizes, at most 16 frames per slice, raw and button delivery, one reset, intact guard samples");
}
