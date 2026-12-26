/* One note per position, matching the Live III Notes setup. These exercise
   both note-off conventions, without synthesizing events on Scratch Capture. */
static void strip_set(Effect*e,int mode){
    const char *names[]={"Off","Hold","Snap Open"};
    char v[32]={0};e->set(e,DJ_STRIP_MODE,mode*.5f);pump(e);
    T(e->get(e,DJ_STRIP_MODE)==mode*.5f);
    T(e->dispatch(e,7,DJ_STRIP_MODE,0,v,0)==1);
    T(!strcmp(v,names[mode]));
}
static void strip_read(Effect*e,const char *expected){
    char status[32]={0};
    T(e->dispatch(e,7,DJ_STRIP_STATUS,0,status,0)==1);
    if(strcmp(status,expected))fprintf(stderr,"strip got %s expected %s\n",status,expected);
    T(!strcmp(status,expected));
}
static void strip_learn(Effect*e,int a,int b){
    e->set(e,DJ_STRIP_LEARN,1);pump(e);e->set(e,DJ_STRIP_LEARN,0);pump(e);
    strip_read(e,"Tap bottom");
    message(e,0x90,a,120);strip_read(e,"Lift finger");
    message(e,0x80,a,64);strip_read(e,"Tap top");
    message(e,0x91,b,120);strip_read(e,"Retry top");
    message(e,0x81,b,0);
    message(e,0x90,a,120);strip_read(e,"Retry top");
    message(e,0x90,a,0);
    message(e,0x90,b,120);strip_read(e,"Lift finger");
    message(e,0x90,b,0);
}
static void strip_test(int rate){
    Effect*e=open_case(rate);
    T(e->get(e,DJ_STRIP_MODE)==0);
    strip_read(e,"Try MIDI 0-15");
    message(e,0x90,0,98);message(e,0x80,0,0);expect_pos(e,127);
    strip_learn(e,0,15);strip_read(e,"Ch1  0-15");
    T(e->get(e,DJ_STRIP_MODE)==.5f);
    message(e,0xbf,109,126);T(energy(e)>1.);
    message(e,0x90,0,110);message(e,0x90,0,0);
    expect_pos(e,0);T(energy(e)<.001);
    for(int j=0;j<=15;j++){
        message(e,0x90,j,100);
        /* Allow a complete interpolated move for the endpoint assertions. */
        for(int k=0;k<16;k++)pump(e);
        T(fabs(e->get(e,7)-j/15.)<.001);
        T(fabs(e->get(e,247)-j/15.)<.001);
        message(e,0x80,j,0);pump(e);pump(e);
        T(fabs(e->get(e,7)-j/15.)<.001);
    }
    strip_set(e,2);
    message(e,0x91,0,100);message(e,0x81,0,0);expect_pos(e,127);
    message(e,0x90,0,88);
    for(int i=0;i<330;i++)pump(e);
    T(energy(e)<.001);expect_pos(e,0);T(e->get(e,247)==0.);
    message(e,0x80,0,80);expect_pos(e,0);pump(e);pump(e);
    expect_pos(e,127);T(energy(e)>1.);T(e->get(e,247)==1.f);
    /* Adjacent, briefly separated notes and legato transitions. */
    message(e,0x90,0,89);message(e,0x90,0,0);expect_pos(e,0);
    message(e,0x90,1,89);pump(e);pump(e);T(fabs(e->get(e,7)-1./15)<.001);
    message(e,0x90,0,90);message(e,0x80,1,0);pump(e);pump(e);expect_pos(e,0);
    message(e,0x90,0,0);pump(e);pump(e);expect_pos(e,127);
    /* A held cut pad remains authoritative after releasing the strip. */
    message(e,0x90,45,127);message(e,0x90,0,100);message(e,0x80,0,0);pump(e);pump(e);
    expect_pos(e,127);T(e->get(e,247)==0);T(energy(e)<.001);
    message(e,0x80,45,0);T(energy(e)>1.);
    e->set(e,9,1);pump(e);
    message(e,0x90,15,112);T(energy(e)<.001);
    message(e,0x80,15,64);T(energy(e)>1.);expect_pos(e,0);
    e->set(e,9,0);pump(e);
    message(e,0x90,0,101);message(e,0xb0,123,0);expect_pos(e,127);
    message(e,0x90,0,101);message(e,0xbf,109,1);expect_pos(e,127);
    message(e,0x90,0,101);message(e,0x80,0,0);
    message(e,0xbf,110,54);pump(e);pump(e);expect_pos(e,54);
    message(e,0x90,0,101);
    for(int j=0;j<512;j++){unsigned char b[]={0xb0,79,j&127};cc(e,b);}
    message(e,0x80,0,0);pump(e);pump(e);expect_pos(e,127);
    message(e,0x90,0,101);strip_set(e,0);expect_pos(e,127);
    message(e,0x90,0,101);message(e,0x80,0,0);expect_pos(e,127);
    T(capture(e)==0);
    printf("PASS %d Hz strip Hold, Snap Open audio and display, reverse, long hold, gate priority, slides, stop and no MIDI echo\n",rate);
    e=open_case(rate);strip_learn(e,24,39);strip_read(e,"24-39 busy > 0-15");
    T(e->get(e,DJ_STRIP_MODE)==0);
    strip_learn(e,92,96);T(e->get(e,DJ_STRIP_MODE)==0);
    strip_learn(e,15,0);strip_read(e,"Ch1  15-0");
    strip_set(e,2);
    e->set(e,DJ_STRIP_LEARN,1);pump(e);message(e,0x90,11,100);message(e,0x80,11,0);
    e->set(e,DJ_STRIP_CANCEL,1);pump(e);strip_read(e,"Ch1  15-0");
    message(e,0x90,15,100);expect_pos(e,0);
    void*state=NULL;intptr_t n=e->dispatch(e,23,0,0,&state,0);T(n>0&&state);
    void*copy=malloc(n);T(copy);memcpy(copy,state,n);
    strip_set(e,0);
    T(e->dispatch(e,24,0,n,copy,0)==1);free(copy);pump(e);
    strip_read(e,"Ch1  15-0");T(e->get(e,DJ_STRIP_MODE)==1);expect_pos(e,127);
    message(e,0x90,15,100);expect_pos(e,0);message(e,0x80,15,0);pump(e);pump(e);
    expect_pos(e,127);
    e->set(e,96,1);pump(e);message(e,0xb0,1,56);pump(e);pump(e);expect_pos(e,56);
    choose_bend(e,1);bend(e,1,16383);pitch_check(e,8);expect_pos(e,56);
    T(capture(e)==0);
    puts("PASS strip shared notes safeguard, cancel, learned endpoints, state recall, CC1 and bend remain independent");
    e=open_case(rate);strip_learn(e,0,15);strip_set(e,2);
    xy(e,.2);pump(e);
    message(e,0x90,0,99);
    for(int j=1;j<6;j++){xy(e,.2+j*.08);for(int k=0;k<7;k++)pump(e);}
    expect_pos(e,0);message(e,0x80,0,64);pump(e);pump(e);expect_pos(e,127);
    e->set(e,48,.5);e->set(e,49,.5);pump(e);
    int nmsg=capture(e),grabs=0,lifts=0;
    for(int j=0;j<nmsg;j++){
        T(logdata[j][1]!=110);
        if(logdata[j][1]==108){if(logdata[j][2])grabs++;else lifts++;}
    }
    T(grabs==1 && lifts==1);
    puts("PASS strip during platter capture, no CC110 duplicates, queued releases and immediate new edits");
}
