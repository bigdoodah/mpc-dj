/* Included after deck_t. All mutations happen under the engine lock. */
enum { MAP_IDLE, MAP_AUTO, MAP_ONE, MAP_CHECK };
static unsigned char *map_bank(deck_t*d,int i){
    return i==0?d->bank_a_note:i==1?d->b_note:d->extra[i-2];
}
static int map_enabled(deck_t*d,int i){return i<2||d->enabled[i-2];}
static int map_reserved(deck_t*d,int note){
    if(d->cut_note_custom&&d->cut_note==note)return 1;
    return 0;
}
static int map_valid(deck_t*d,const unsigned char*a,int count){
    for(int i=0;i<count;i++)
        if(a[i]>127||memchr(a,a[i],i)||map_reserved(d,a[i]))return 0;
    return 1;
}
static void map_install(deck_t*d,const unsigned char*a){
    for(int i=0;i<6;i++)memcpy(map_bank(d,i),a+16*i,16);
    d->bank_a_custom=d->b_custom=d->enabled[0]=d->enabled[1]=d->enabled[2]=d->enabled[3]=1;
    d->a13_down=0;
}
static void map_load(deck_t*d,const char*dir){
    if(!dir||!*dir)return;
    int n=snprintf(d->map_path,sizeof d->map_path,"%s/.mpc-dj-pads-v1",dir);
    if(n<0||(size_t)n>=sizeof d->map_path){d->map_path[0]=0;return;}
    FILE*f=fopen(d->map_path,"rb");
    if(!f)return;
    unsigned char a[96];
    int count=fread(a,1,96,f);
    if((count==64||count==96)&&fgetc(f)==EOF&&!ferror(f)&&map_valid(d,a,count)){
        if(count==96)map_install(d,a);
        else{
            for(int i=0;i<4;i++)memcpy(map_bank(d,i),a+16*i,16);
            d->bank_a_custom=d->b_custom=d->enabled[0]=d->enabled[1]=1;
        }
    }
    fclose(f);
}
static void map_cancel(deck_t*d){
    d->map_mode=d->learning=d->b_learning=d->cut_learn_active=0;
    d->bank_a_learn_active=d->conflict=0;
    d->map_msg[0]=0;
    d->bank_a_revision++;
}
static void map_command(deck_t*d,const char*k){
    map_cancel(d);
    if(!strcmp(k,"map_auto")){
        d->map_mode=MAP_AUTO;
        strcpy(d->map_msg,"Press physical A01");
    }else if(!strcmp(k,"map_check")){
        d->map_mode=MAP_CHECK;
        strcpy(d->map_msg,"Check: hit any pad");
    }else if(!strncmp(k,"map_view",8)){
        int i=atoi(k+8);if(i>=0&&i<6)d->map_view=i;
    }else if(!strncmp(k,"map_fix",7)){
        int i=atoi(k+7);if(i<0||i>=16)return;
        if(!map_enabled(d,d->map_view)){strcpy(d->map_msg,"Auto Map first");return;}
        d->map_mode=MAP_ONE;d->map_pad=i;
        snprintf(d->map_msg,sizeof d->map_msg,"Hit pad for %c%02d",'A'+d->map_view,i+1);
    }else if(!strcmp(k,"map_save")){
        if(!d->enabled[0]||!d->enabled[1]||!d->enabled[2]||!d->enabled[3]){strcpy(d->map_msg,"Map all banks first");return;}
        unsigned char a[96];
        for(int i=0;i<6;i++)memcpy(a+16*i,map_bank(d,i),16);
        if(!map_valid(d,a,96)){strcpy(d->map_msg,"Resolve overlaps");return;}
        memcpy(d->map_write,a,96);d->map_pending=1;
        strcpy(d->map_msg,"Saving default...");
    }
}
static void map_hit(deck_t*d,int note){
    d->bank_a_revision++;
    int b=d->map_view,i=d->map_pad;
    if(d->map_mode==MAP_AUTO){
        if(note>32){strcpy(d->map_msg,"Lower octave: hit A01");return;}
        unsigned char a[96];
        for(int j=0;j<96;j++){
            if(map_reserved(d,note+j)){
                snprintf(d->map_msg,sizeof d->map_msg,"CUT uses %d",note+j);return;
            }
            a[j]=note+j;
        }
        map_install(d,a);d->map_view=0;
        snprintf(d->map_msg,sizeof d->map_msg,"Mapped %d-%d",note,note+95);
    }else{
        int check=d->map_mode==MAP_CHECK;
        if(map_reserved(d,note)){strcpy(d->map_msg,"CUT in use");return;}
        for(int j=0;j<96;j++){
            if(!map_enabled(d,j/16)||map_bank(d,j/16)[j%16]!=note)continue;
            if(!check&&j==16*b+i)continue;
            snprintf(d->map_msg,sizeof d->map_msg,check?"Note %d = %c%02d":"%d used by %c%02d",note,'A'+j/16,1+j%16);
            return;
        }
        if(check){snprintf(d->map_msg,sizeof d->map_msg,"Unmapped note %d",note);return;}
        map_bank(d,b)[i]=note;
        if(b==0){d->bank_a_custom=1;d->a13_down=0;}
        if(b==1)d->b_custom=1;
        snprintf(d->map_msg,sizeof d->map_msg,"%c%02d = %d",'A'+b,i+1,note);
    }
    d->map_mode=MAP_IDLE;
}
/* Snapshot while locked. The bridge performs disk I/O on the UI worker. */
int vs_map_pending(void*inst,char*path,unsigned char*out){
    deck_t*d=inst;if(!d->map_pending)return 0;
    d->map_pending=0;strcpy(path,d->map_path);memcpy(out,d->map_write,96);return 1;
}
void vs_map_result(void*inst,int ok){
    deck_t*d=inst;
    if(!d->map_pending&&!strcmp(d->map_msg,"Saving default...")){
        strcpy(d->map_msg,ok?"Default saved":"Save failed");d->bank_a_revision++;
    }
}
