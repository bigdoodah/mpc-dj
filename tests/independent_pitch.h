/* Loaded by test_independent_fader.c. Fixture 1.wav is a 330 Hz sine. */
static void pitch_check(Effect *e,double pct){
    double actual=e->get(e,4)*40.-20.;
    if(fabs(actual-pct)>.0061)fprintf(stderr,"pitch %.5f expected %.5f\n",actual,pct);
    T(fabs(actual-pct)<=.0061);
}
static void set_pct(Effect *e,float pct){
    e->set(e,4,.5f+pct/40.f);
}
static void pitch_reset(Effect *e){
    e->set(e,30,1);e->set(e,30,0);
}
static unsigned unpack(int i){
    T(logdata[i][1]==26 && logdata[i+1][1]==58);
    return logdata[i][2]*128u+logdata[i+1][2];
}
static double read_hz(Effect *e,int rate){
    float l[128],r[128],*out[]={l,r};
    /* Allow the SC1000 motor to settle for at least 0.4 s before frequency measurement. */
    for(int i=0;i<150;i++)pump(e);
    int start=-1,last=-1,cycles=0;
    float prev=0.f;
    for(int j=0;j<75;j++){
        e->render(e,NULL,out,128);
        for(int k=0;k<128;k++){
            if(prev<0.f&&l[k]>=0.f){
                if(start<0)start=j*128+k;else cycles++;
                last=j*128+k;
            }
            prev=l[k];
        }
    }
    T(cycles>30 && last>start);
    return (double)rate*cycles/(last-start);
}
static void record_pitch(int rate){
    Effect *e=open_case(rate);
    e->set(e,29,1);
    set_pct(e,0);pump(e);
    /* A clipped slider at either extreme should still yield a single pair. */
    e->set(e,4,0);pump(e);
    for(int k=-160;k<=160;k++){
        set_pct(e,k/10.f);pump(e);
        set_pct(e,k/10.f);pump(e);
        pitch_check(e,k/10.);T(e->get(e,2)<.5f);
    }
    e->set(e,4,1);pump(e);
    pitch_reset(e);pump(e);pitch_check(e,0);
    set_pct(e,3.71f);pitch_reset(e);set_pct(e,-5.23f);pump(e);
    pitch_check(e,-5.23);
    int n=capture(e);
    T(n==648);
    for(int i=0;i<321;i++){
        unsigned pos=unpack(2*i);
        double p=(i-160)/10.;
        double decoded=((int)pos-8192)*(pos<8192?1./512.:16./8191.);
        T(fabs(p-decoded)<.00101);
        if(i)T(pos>unpack(2*i-2));
    }
    T(unpack(0)==0 && unpack(320)==8192 && unpack(640)==16383);
    T(logdata[642][1]==118 && logdata[642][2]==60);
    T(logdata[645][1]==118 && logdata[645][2]==124);
    T(unpack(643)>8192 && unpack(646)<8192);
    printf("PASS %d Hz: 321 high-resolution pitch steps, no redundant events, no motor, cuts or grabs, ordered resets\n",rate);
    e=open_case(rate);
    e->set(e,29,1);
    for(int i=0;i<321;i++){
        /* Also cover hosts that reorder CCs at the same sample. */
        cc(e,logdata[2*i+(i&1)]);cc(e,logdata[2*i+1-(i&1)]);pump(e);
        pitch_check(e,(i-160)/10.);T(e->get(e,2)<.5f);expect_pos(e,127);
    }
    for(int i=642;i<n;i++){
        cc(e,logdata[i]);pump(e);
        if(i==642||i==645)pitch_check(e,0);
        if(i==644)pitch_check(e,3.71);
    }
    pitch_check(e,-5.23);
    void *state=NULL;
    intptr_t len=e->dispatch(e,23,0,0,&state,0);T(len>0&&state);
    void *copy=malloc(len);T(copy);memcpy(copy,state,len);
    message(e,0xb0,8,127);pitch_check(e,16);
    T(e->dispatch(e,24,0,len,copy,0)==1);free(copy);pump(e);
    pitch_check(e,-5.23);
    message(e,0xb0,26,0);message(e,0xb0,58,0);pitch_check(e,-5.23);
    T(capture(e)==0);
    puts("PASS pitch MIDI replay, old CC8 input, state recall and channel isolation, zero echo");
    e=open_case(rate);
    e->set(e,29,1);
    message(e,0xbf,109,126);
    for(int i=0;i<3;i++){
        if(i==2)message(e,0xbf,118,60);
        else{cc(e,logdata[640*i]);cc(e,logdata[640*i+1]);pump(e);}
        double hz=read_hz(e,rate),expected=330.*(i==0?.84:i==1?1.16:1.);
        printf("Measured %.2f Hz, expected %.2f Hz\n",hz,expected);
        T(fabs(hz-expected)<.35);
    }
    e->set(e,29,0);
    cc(e,logdata[640]);cc(e,logdata[641]);pump(e);
    T(fabs(read_hz(e,rate)-356.4)<.35);
    T(capture(e)==0);
    puts("PASS audible replay at both ranges and exact reset on 330 Hz tone");
}
static void pitch_overdub(int rate){
    Effect *e=open_case(rate);
    message(e,0xbf,109,126);
    xy(e,.19);pump(e);
    message(e,0xbf,26,48);message(e,0xbf,58,0);pitch_check(e,-4);
    xy(e,.43);e->set(e,7,0);pump(e);
    xy(e,.62);e->set(e,7,1);pump(e);
    message(e,0xbf,118,60);pitch_check(e,0);
    e->set(e,48,.5);e->set(e,49,.5);pump(e);
    int count=capture(e),grabs=0,lifts=0,cuts=0;
    for(int j=0;j<count;j++){
        int c=logdata[j][1];
        T(c!=26&&c!=58&&c!=118);
        if(c==108){if(logdata[j][2])grabs++;else lifts++;}
        if(c==110)cuts++;
    }
    T(grabs==1 && lifts==1 && cuts==2);
    e=open_case(rate);
    set_pct(e,-2.f);pump(e);
    for(int j=0;j<count;j++){
        cc(e,logdata[j]);pump(e);
        if(logdata[j][1]==108&&logdata[j][2]){pitch_check(e,-2);set_pct(e,6.f);pump(e);}
        if(logdata[j][1]==110)expect_pos(e,logdata[j][2]);
    }
    pitch_check(e,6);
    pitch_reset(e);pump(e);
    T(capture(e)==5);
    T(unpack(0)==7168&&unpack(2)>8192&&logdata[4][1]==118);
    e=open_case(rate);
    xy(e,.19);set_pct(e,-1.f);e->set(e,7,0);pump(e);
    xy(e,.41);set_pct(e,2.f);e->set(e,7,1);pump(e);
    e->set(e,48,.5);e->set(e,49,.5);pitch_reset(e);pump(e);
    count=capture(e);
    int pairs=0,reset=0;grabs=lifts=cuts=0;
    for(int j=0;j<count;j++){
        int c=logdata[j][1];
        if(c==26){T(j+1<count);T(unpack(j)>0);j++;pairs++;}
        else T(c!=58);
        if(c==108){if(logdata[j][2])grabs++;else lifts++;}
        if(c==110)cuts++;
        if(c==118)reset++;
    }
    T(pairs==2 && cuts==2 && reset==1 && grabs==1 && lifts==1);
    puts("PASS pitch overdubs in both orders plus simultaneous pitch, reset, crossfader and platter");
}
