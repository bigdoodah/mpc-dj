#pragma once
/* Only the non-render worker opens files. Snapshot immutable sample references
   under the bridge lock, then release the lock before writing or decoding. */
typedef struct {uint32_t tag,bits;double marks[8];Mix mix;char names[8][128];} Kit;
static void put32(unsigned char*p,uint32_t x){for(int i=0;i<4;i++)p[i]=(unsigned char)(x>>(8*i));}
static int write24(const char*path,const float*buf,unsigned start,unsigned n,unsigned rate,unsigned cap){
    if(!buf||!n)return 0;
    FILE*f=fopen(path,"wbx");if(!f)return 0;
    unsigned char h[44]="RIFF";memcpy(h+8,"WAVEfmt ",8);put32(h+4,36+n*6);put32(h+16,16);h[20]=1;h[22]=2;
    put32(h+24,rate);put32(h+28,rate*6);h[32]=6;h[34]=24;memcpy(h+36,"data",4);put32(h+40,n*6);
    int ok=fwrite(h,1,44,f)==44;unsigned char block[6144];
    for(unsigned i=0;i<n&&ok;){
        unsigned count=n-i>1024?1024:n-i;
        for(unsigned a=0;a<count;a++){
            unsigned pos=(i+a+start)%cap;
            for(int ch=0;ch<2;ch++){
                uint32_t z=(uint32_t)(int32_t)lrintf(fminf(1,fmaxf(-1,buf[2*pos+ch]))*8388607.f);
                unsigned char*b=block+a*6+ch*3;b[0]=z;b[1]=z>>8;b[2]=z>>16;
            }
        }
        ok=fwrite(block,6,count,f)==count;i+=count;
    }
    if(fclose(f)!=0)ok=0;
    if(!ok)unlink(path);
    return ok;
}
void five_worker(void*p,pthread_mutex_t*lock){
    deck_t*d=p;Studio*v=&d->studio;
    pthread_mutex_lock(lock);int job=v->job;
    if(!job){pthread_mutex_unlock(lock);return;}
    int slot=v->kit,dry=v->dry,trim=v->trim;Clip*c=&v->clips[v->live^1];sample_t*q[8]={0};
    Kit kit={.tag=0x354A444D};
    if(job==2){
        kit.mix=v->m;
        for(int j=0;j<8;j++){
            int t=hot_target(d,j+1);sample_t*sm=d->slots[t];
            if(!sm||!sm->data||(t<8&&!(d->cue_valid[t]&(2u<<j))))continue;
            atomic_fetch_add(&sm->refs,1);q[j]=sm;kit.bits|=1u<<j;
            kit.marks[j]=marker(d,t,j+1);memcpy(kit.names[j],sm->name,128);
        }
    }
    pthread_mutex_unlock(lock);
    char path[4224],dir[4160],msg[40]="Write failed";int ok=0;
    if(job==1){
        for(int i=1;i<=9999;i++){
            snprintf(path,sizeof path,"%s/Cut-%04d.wav",v->directory,i);
            if(access(path,F_OK)==0)continue;
            float*audio=dry?c->dry:c->buf;unsigned start=c->start,n=c->n;
            if(trim&&audio){
                while(n>1&&fabsf(audio[2*start])+fabsf(audio[2*start+1])<.0001f){n--;start=(start+1)%DJ_SIZE;}
                while(n>1){unsigned at=(start+n-1)%DJ_SIZE;if(fabsf(audio[2*at])+fabsf(audio[2*at+1])>.0001f)break;n--;}
            }
            ok=write24(path,audio,start,n,(unsigned)c->rate,DJ_SIZE);
            if(ok)snprintf(msg,sizeof msg,"Saved Cut-%04d.wav",i);
            break;
        }
    }else{
        snprintf(dir,sizeof dir,"%s/Kit-%02d",v->directory,slot);
        if(job==2){
            if(!kit.bits)strcpy(msg,"Set a cue first");
            else if(mkdir(dir,0755)){
                if(errno==EEXIST)strcpy(msg,"Kit full. Change slot");
            }else{
                ok=1;
                for(int j=0;j<8&&ok;j++)if(q[j]){
                    snprintf(path,sizeof path,"%s/A%02d.wav",dir,j+1);
                    ok=write24(path,q[j]->data,0,q[j]->frames,SR,q[j]->frames);
                }
                if(ok){snprintf(path,sizeof path,"%s/cues.dj5",dir);FILE*f=fopen(path,"wbx");
                    ok=f&&fwrite(&kit,sizeof kit,1,f)==1;if(f&&fclose(f))ok=0;}
                if(ok)snprintf(msg,sizeof msg,"Kit %02d saved",slot);
            }
        }else{
            snprintf(path,sizeof path,"%s/cues.dj5",dir);
            FILE*f=fopen(path,"rb");ok=f&&fread(&kit,sizeof kit,1,f)==1&&kit.tag==0x354A444D&&kit.bits&&kit.bits<256&&mix_valid(&kit.mix);
            if(f)fclose(f);
            for(int j=0;j<8&&ok;j++){
                q[j]=new_sample();if(!q[j]){ok=0;break;}
                if(!(kit.bits&(1u<<j)))continue;
                int n=snprintf(path,sizeof path,"%s/A%02d.wav",dir,j+1);
                if(n<=0||n>=4096||!load_wav(q[j],path)||!(kit.marks[j]>=0&&kit.marks[j]<q[j]->frames)){ok=0;break;}
                compute_waveform(q[j]);memcpy(q[j]->path,path,n+1);
                memcpy(q[j]->name,kit.names[j],127);q[j]->name[127]=0;
            }
            strcpy(msg,ok?"Kit loaded":"Kit missing or invalid");
        }
    }
    pthread_mutex_lock(lock);
    if(job==3&&ok){
        /* A kit must not change the project's transport preference. */
        kit.mix.follow=v->m.follow;
        stop_custom(v);v->m=kit.mix;
        v->synced=0;d->bpm=v->manual;d->bypass=0;d->hot_store=0;d->motor=0;
        for(int j=0;j<8;j++){
            sample_t*old=d->slots[j+8];d->slots[j+8]=q[j];q[j]=old;
            d->pinned|=1u<<j;d->cue_valid[j+8]=0;d->active_cue[j+8]=0;d->cue_valid[d->base_slot]&=~(2u<<j);
            if(kit.bits&(1u<<j)){d->cue_valid[j+8]=2u<<j;d->cue_points[j+8][j+1]=kit.marks[j];}
        }
        int first=0;while(!(kit.bits&(1u<<first)))first++;
        hot_trigger(d,first+1);d->bank_a_revision++;d->wave_revision++;
    }
    tell(v,msg);v->job=0;pthread_mutex_unlock(lock);
    for(int i=0;i<8;i++)free_sample(q[i]);
}

