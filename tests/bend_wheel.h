/* Host-side pitch bend is a single 14-bit MIDI event. Emulate a keyboard
   input and sequencer replay without duplicating it to Touch MIDI. */
static void bend(Effect *e,int chan,int code){
    message(e,0xe0|(chan-1),code&127,(code>>7)&127);
}
static void choose_bend(Effect *e,int index){
    const char *names[]={"Off","Pitch Fader","Pitch Nudge"};
    char name[64]={0};
    e->set(e,DJ_BEND_MODE,index*.5f);pump(e);
    T(e->get(e,DJ_BEND_MODE)==index*.5f);
    T(e->dispatch(e,7,DJ_BEND_MODE,0,name,0)==1);
    T(!strcmp(name,names[index]));
}
static void replay_base(Effect *e,unsigned code){
    unsigned char hi[]={0xbf,26,(code>>7)&127},lo[]={0xbf,58,code&127};
    cc(e,hi);cc(e,lo);pump(e);
}
static void bend_state(Effect *e,int index,float expected){
    void *p=NULL;
    intptr_t n=e->dispatch(e,23,0,0,&p,0);T(n>0&&p);
    void *copy=malloc(n);T(copy);memcpy(copy,p,n);
    choose_bend(e,0);message(e,0xb0,8,0);
    T(e->dispatch(e,24,0,n,copy,0)==1);free(copy);pump(e);
    T(e->get(e,DJ_BEND_MODE)==index*.5f);
    pitch_check(e,expected);
}
static void bend_positions(int rate){
    Effect *e=open_case(rate);
    T(e->get(e,DJ_BEND_MODE)==0.f);
    T(e->dispatch(e,26,DJ_BEND_MODE,0,NULL,0)==0);
    replay_base(e,9728);pitch_check(e,3);
    bend(e,1,0);bend(e,1,8192);pitch_check(e,3);
    choose_bend(e,1);
    for(int wide=0;wide<2;wide++){
        e->set(e,29,(float)wide);pump(e);
        int size=wide?16:8;
        for(int k=0;k<=128;k++){
            int x=k==128?16383:k*128;
            bend(e,(k%16)+1,x);
            pitch_check(e,(x-8192)*size/(x<8192?8192.:8191.));
        }
        bend(e,1,8192);pitch_check(e,0);
        bend(e,1,8192+19);pitch_check(e,19*size/8191.);
    }
    bend(e,1,16383);pitch_check(e,16);
    bend_state(e,1,0);
    choose_bend(e,2);
    replay_base(e,9728);
    bend(e,1,16383);pitch_check(e,5);
    bend(e,1,0);pitch_check(e,1);
    bend(e,1,8192);pitch_check(e,3);
    bend(e,1,12288);pitch_check(e,4);
    bend_state(e,2,3);
    bend(e,1,0);replay_base(e,6144);pitch_check(e,-6);
    bend(e,1,8192);pitch_check(e,-4);
    replay_base(e,0);bend(e,1,0);pitch_check(e,-16);
    bend(e,1,8192);pitch_check(e,-16);
    bend(e,1,16383);pitch_check(e,-14);
    choose_bend(e,0);pitch_check(e,-16);
    replay_base(e,9728);choose_bend(e,2);e->set(e,29,0);
    for(int j=0;j<3;j++){
        bend(e,5,16383);pitch_check(e,5);
        message(e,0xb4,(int[]){120,121,123}[j],0);pitch_check(e,3);
    }
    bend(e,1,0);message(e,0xbf,118,60);pitch_check(e,0);
    replay_base(e,9728);bend(e,1,0);message(e,0xbf,109,1);pitch_check(e,3);
    bend(e,3,16383);e->dispatch(e,12,0,0,NULL,0);pitch_check(e,3);
    e->dispatch(e,12,0,1,NULL,0);
    Midi m={.type=1,.byteSize=sizeof m,.deltaFrames=192,.midiData={0xe2,0,0,0}};
    Events ev={.count=1,.events={&m,NULL}};
    T(e->dispatch(e,25,0,0,&ev,0)==1);pump(e);pitch_check(e,3);
    pump(e);pitch_check(e,1);bend(e,3,8192);pitch_check(e,3);
    T(e->get(e,2)<.5f);expect_pos(e,127);T(capture(e)==0);
    printf("PASS %d Hz pitch wheel: Off, Fader, Nudge, center, 16 channels, both ranges, held saves, stops, timing, no Touch MIDI echo\n",rate);
}
static void bend_audio(int rate){
    for(int mode=1;mode<=2;mode++){
        Effect *e=open_case(rate);
        choose_bend(e,mode);e->set(e,29,0);
        e->set(e,96,1);message(e,0xb0,1,127);
        replay_base(e,9728);
        message(e,0xbf,109,126);
        int pos[]={0,16383,8192},pct[][3]={{-8,8,0},{1,5,3}};
        for(int j=0;j<3;j++){
            int p=pct[mode-1][j];
            bend(e,1,pos[j]);pitch_check(e,p);expect_pos(e,127);
            double target=330.*(1.+p*.01),actual=read_hz(e,rate);
            printf("Wheel mode %d at %+d%%: measured %.3f Hz, expected %.3f Hz\n",mode,p,actual,target);
            T(fabs(actual-target)<.35);
        }
        bend(e,1,16383);message(e,0xb0,1,0);T(energy(e)<.001);
        pitch_check(e,pct[mode-1][1]);message(e,0xb0,1,127);T(energy(e)>1.);
        bend(e,1,8192);pitch_check(e,pct[mode-1][2]);
        T(capture(e)==0);
    }
    puts("PASS recorded pitch bend audio with CC1 crossfader, independent mid-take mute, open and center");
}
static void bend_overdub(int rate){
    Effect *e=open_case(rate);
    e->set(e,29,0);choose_bend(e,2);set_pct(e,3);pump(e);
    bend(e,1,16383);pitch_check(e,5);
    xy(e,.2);e->set(e,7,0);pump(e);
    bend(e,1,0);pitch_check(e,1);
    xy(e,.45);e->set(e,7,1);set_pct(e,4);pump(e);pitch_check(e,2);
    e->set(e,48,.5);e->set(e,49,.5);pump(e);
    bend(e,1,8192);pitch_check(e,4);
    int n=capture(e),pairs=0,cuts=0,grabs=0,lifts=0;
    for(int i=0;i<n;i++){
        int c=logdata[i][1];
        if(c==26){
            T(i+1<n);unsigned word=unpack(i);T(word==(pairs?10240u:9728u));pairs++;i++;
        }else T(c!=58 && c!=118);
        if(c==110)cuts++;
        if(c==108){if(logdata[i][2])grabs++;else lifts++;}
    }
    T(pairs==2&&cuts==2&&grabs==1&&lifts==1);
    e=open_case(rate);choose_bend(e,2);bend(e,1,0);
    for(int i=0;i<n;i++){
        cc(e,logdata[i]);pump(e);
        if(logdata[i][1]==110)expect_pos(e,logdata[i][2]);
    }
    pitch_check(e,2);bend(e,1,8192);pitch_check(e,4);T(capture(e)==0);
    puts("PASS pitch bend over a scratch and CC110, independent CC26/58 base changes, replay in both orders");
}
