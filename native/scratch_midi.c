#define _POSIX_C_SOURCE 200809L
#include "scratch_midi.h"
#include <dlfcn.h>
#include <errno.h>
#include <sound/asequencer.h>
#include <time.h>

int vs_midi_out(VSMidiOut*m,const uint8_t*data,unsigned n){
    if(atomic_load_explicit(&m->ready,memory_order_acquire)!=1)return 0;
    const unsigned h=atomic_load_explicit(&m->head,memory_order_relaxed);
    const unsigned t=atomic_load_explicit(&m->tail,memory_order_acquire);
    /* Normal traffic cannot consume the final platter and cut releases.
       Each release may arrive first, even if the worker never drains. */
    const int cut_up=n==1&&data[0]==119&&data[1]==0;
    const int lift=n&&n<=4&&data[2*n-2]==VS_CC_GRAB&&data[2*n-1]==0;
    unsigned reserve=VS_RELEASE_SLOTS;
    if(cut_up||lift){
        reserve=0;
        /* After the first release, reserve the remainder for the other.
           Ignore redundant releases if no intervening press could fit. */
        unsigned used=h-t;
        unsigned normal=VS_MIDI_Q-VS_RELEASE_SLOTS;
        for(unsigned j=normal;j<used;j++){
            unsigned slot=(t+j)%VS_MIDI_Q;
            if(m->queue[slot][0]==(cut_up?119:VS_CC_GRAB)&&m->queue[slot][1]==0)return 1;
        }
        if(used<=normal)reserve=cut_up?4:1;
    }
    if(h-t+n>VS_MIDI_Q-reserve){atomic_store(&m->overflow,1);return 0;}
    for(unsigned i=0;i<n;i++){
        m->queue[(h+i)%VS_MIDI_Q][0]=data[2*i];
        m->queue[(h+i)%VS_MIDI_Q][1]=data[2*i+1];
    }
    atomic_store_explicit(&m->head,h+n,memory_order_release);
    return 1;
}
static void *worker(void *arg){
    VSMidiOut*m=arg;
    void*lib=dlopen("libasound.so.2",RTLD_LOCAL|RTLD_NOW);
    void*seq=NULL;
    if(!lib)goto done;
    int (*open_)(void**,const char*,int,int)=dlsym(lib,"snd_seq_open");
    int (*close_)(void*)=dlsym(lib,"snd_seq_close");
    int (*name_)(void*,const char*)=dlsym(lib,"snd_seq_set_client_name");
    int (*port_)(void*,const char*,unsigned,unsigned)=dlsym(lib,"snd_seq_create_simple_port");
    int (*send_)(void*,struct snd_seq_event*)=dlsym(lib,"snd_seq_event_output_direct");
    if(!open_||!close_||!name_||!port_||!send_)goto done;
    /* ALSA_SEQ_OPEN_OUTPUT=1, ALSA_SEQ_NONBLOCK=1 */
    if(open_(&seq,"default",1,1)<0){seq=NULL;goto done;}
    name_(seq,"SC1000 Touch MIDI");
    const int port=port_(seq,"Scratch Capture",SNDRV_SEQ_PORT_CAP_READ|SNDRV_SEQ_PORT_CAP_SUBS_READ,
                         SNDRV_SEQ_PORT_TYPE_MIDI_GENERIC|SNDRV_SEQ_PORT_TYPE_APPLICATION);
    if(port<0||port>255){close_(seq);goto done;}
    atomic_store_explicit(&m->ready,1,memory_order_release);
    const struct timespec pause={0,1500000};
    while(!atomic_load(&m->stop)){
        unsigned t=atomic_load_explicit(&m->tail,memory_order_relaxed);
        const unsigned h=atomic_load_explicit(&m->head,memory_order_acquire);
        while(t!=h&&!atomic_load(&m->stop)){
            struct snd_seq_event e={0};
            e.type=SNDRV_SEQ_EVENT_CONTROLLER;
            e.queue=SNDRV_SEQ_QUEUE_DIRECT;
            e.source.port=(unsigned char)port;
            e.dest.client=SNDRV_SEQ_ADDRESS_SUBSCRIBERS;
            e.data.control.channel=15;
            e.data.control.param=m->queue[t%VS_MIDI_Q][0];
            e.data.control.value=m->queue[t%VS_MIDI_Q][1];
            const int rc=send_(seq,&e);
            if(rc==-EAGAIN||rc==-EINTR)break;
            /* No subscribers is normal before the user routes the port. */
            t++;
        }
        atomic_store_explicit(&m->tail,t,memory_order_release);
        nanosleep(&pause,NULL);
    }
    close_(seq);
done:
    if(lib)dlclose(lib);
    atomic_store_explicit(&m->ready,-1,memory_order_release);
    return NULL;
}
void vs_midi_start(VSMidiOut*m){
    if(!m->started)m->started=pthread_create(&m->worker,NULL,worker,m)==0;
}
void vs_midi_stop(VSMidiOut*m){
    if(m->started){atomic_store(&m->stop,1);pthread_join(m->worker,NULL);m->started=0;}
}
