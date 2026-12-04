/* Test-only local stand-in for ALSA: checks addressing and collects CCs. */
#include <sound/asequencer.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int snd_seq_open(void**seq,const char*name,int mode,int flags){
    const char*p=getenv("VS_TEST_MIDI_CAPTURE");
    if(!p||strcmp(name,"default")||mode!=1||flags!=1)return -1;
    *seq=fopen(p,"wb");return *seq?0:-1;
}
int snd_seq_close(void*seq){return fclose(seq);}
int snd_seq_set_client_name(void*seq,const char*n){(void)seq;return strcmp(n,"SC1000 Touch MIDI");}
int snd_seq_create_simple_port(void*seq,const char*n,unsigned caps,unsigned type){
    (void)seq;(void)type;
    return strcmp(n,"Scratch Capture")||!(caps&SNDRV_SEQ_PORT_CAP_SUBS_READ)?-1:4;
}
int snd_seq_event_output_direct(void*seq,struct snd_seq_event*e){
    if(e->source.port!=4||e->dest.client!=SNDRV_SEQ_ADDRESS_SUBSCRIBERS||
       e->queue!=SNDRV_SEQ_QUEUE_DIRECT||e->type!=SNDRV_SEQ_EVENT_CONTROLLER||
       e->data.control.channel!=15)return -1;
    unsigned char cc[]={0xbf,e->data.control.param,e->data.control.value};
    return fwrite(cc,1,3,seq)==3?3:-1;
}
