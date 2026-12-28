/* Verify actual PCM as well as the rendered thumb. Drive two copies of the
   same synthetic record, compare the strip output to a fully open reference. */
static void strip_send(Effect *e,int status,int key,int velocity){
    unsigned char msg[]={status,key,velocity};cc(e,msg);
}
static void strip_render(Effect*e,int frames){
    float l[256],r[256],*buf[]={l,r};
    while(frames>0){int n=frames>256?256:frames;e->render(e,NULL,buf,n);frames-=n;}
}
static void strip_signal(int rate,int mode){
    Effect*e=open_case(rate),*ref=open_case(rate);
    strip_learn(e,0,15);strip_set(e,mode);
    /* Equal pre-roll keeps both motor quanta and record phases aligned. */
    strip_learn(ref,0,15);strip_set(ref,mode);
    e->set(e,8,1);ref->set(ref,8,1);
    message(e,0xbf,109,126);message(ref,0xbf,109,126);
    strip_send(e,0x90,6,100);
    strip_render(e,rate/16);strip_render(ref,rate/16);
    T(fabs(e->get(e,247)-.4)<.00001);
    strip_send(e,0x80,6,0);strip_send(e,0x90,7,100);
    int n=(int)(rate*.040+.5),observed=0;
    double worst=0,signal=0;
    float prev=e->get(e,247);
    /* Odd host buffer sizes, with one Note Off followed by another Note On
       at exactly the same sample time. No audio jumps on either input order. */
    for(int p=0;p<n;){
        float l[53],r[53],*a[]={l,r},x[53],y[53],*b[]={x,y};
        int size=1+(p*31+17)%53;if(size>n-p)size=n-p;
        e->render(e,NULL,a,size);ref->render(ref,NULL,b,size);
        for(int i=0;i<size;i++){
            double pos=(6.+(p+i+1.)/n)/15.;
            double gain=sin(pos*1.5707963267948966);
            worst=fmax(worst,fabs(l[i]-x[i]*gain));
            signal+=fabs(x[i]);
        }
        p+=size;
        float shown=e->get(e,247);
        T(shown>prev && shown<.467f && fabs(shown-(6.+(double)p/n)/15.)<.00001);
        T(fabs(e->get(e,7)-shown)<.0006);
        prev=shown;observed++;
    }
    printf("Strip %d, %d Hz, %d intermediate readings, PCM peak error %.9g, reference %.4f\n",mode,rate,observed-1,worst,signal);
    T(signal>20. && worst<.00001 && observed>30);
    T(fabs(e->get(e,247)-7./15)<.00001);
    strip_send(e,0x80,7,0);strip_render(e,rate/100);
    if(mode==1)T(fabs(e->get(e,247)-7./15)<.00001);
    else expect_pos(e,127);
    ref->dispatch(ref,1,0,0,NULL,0);T(capture(e)==0);
    puts("PASS sample-by-sample strip interpolation, synchronized display and unmodified MIDI input");
}
static void strip_retarget(int rate){
    Effect*e=open_case(rate);strip_learn(e,0,15);e->set(e,8,1);
    for(int m=1;m<=2;m++){
        strip_set(e,m);
        strip_send(e,0x90,5,90);strip_render(e,rate/16);
        strip_send(e,0x90,6,90);strip_send(e,0x80,5,0);strip_render(e,rate/100);
        float p=e->get(e,247);T(p>5.f/15 && p<6.f/15);
        strip_send(e,0x90,5,90);strip_send(e,0x80,6,0);strip_render(e,1);
        float k=e->get(e,247);T(k<p && p-k<.0005);
        strip_render(e,rate/50);T(fabs(e->get(e,247)-5./15)<.00001);
        /* No-burst step across a short gap, then lift midway through a ramp. */
        strip_send(e,0x80,5,0);strip_render(e,rate/1000);
        strip_send(e,0x90,6,90);strip_render(e,rate/500);
        T(e->get(e,247)>5.f/15 && e->get(e,247)<.4f);
        strip_send(e,0x90,6,0);strip_render(e,rate/1000);
        T(e->get(e,247)<.4f);
        void *state=NULL;intptr_t size=e->dispatch(e,23,0,0,&state,0);T(size>0&&state);
        void *copy=malloc(size);T(copy);memcpy(copy,state,size);
        strip_render(e,rate/200);
        if(m==2)expect_pos(e,127);
        strip_render(e,rate/10);
        T(fabs(e->get(e,247)-(m==2?1.:.4))<.00001);
        T(e->dispatch(e,24,0,size,copy,0)==1);free(copy);pump(e);
        T(fabs(e->get(e,247)-(m==2?1.:.4))<.00001);
        /* A direct cut must still be immediate, even during a fade. */
        strip_send(e,0x90,11,90);strip_render(e,rate/500);
        strip_send(e,0x90,0,90);strip_send(e,0x80,11,0);strip_render(e,16);
        expect_pos(e,0);strip_send(e,0x80,0,0);strip_render(e,rate/100);
        /* A hardware or recorded fader can supersede an unfinished ramp. */
        e->set(e,96,1);strip_send(e,0x90,8,100);strip_render(e,rate/500);
        message(e,0xb0,1,77);message(e,0x80,8,0);strip_render(e,rate/10);expect_pos(e,77);
        strip_send(e,0x90,11,100);strip_render(e,rate/500);
        message(e,0xbf,110,33);message(e,0x80,11,0);strip_render(e,rate/10);expect_pos(e,33);
        /* Fast reversal with changing inter-note gaps and hammering the ends. */
        for(int j=0;j<240;j++){
            int key=j%30;key=key>15?30-key:key;
            strip_send(e,0x90,key,127);strip_render(e,1+(j*83)%191);
            float f=e->get(e,247);T(isfinite(f)&&f>=0.f&&f<=1.f);
            strip_send(e,0x80,key,0);
        }
        strip_render(e,rate/10);
        T(fabs(e->get(e,247)-(m==2?1.:1./15.))<.00001);
    }
    T(capture(e)==0);
    puts("PASS both release modes, fast retargeting, handoff, interrupted ramps, 480 rapid notes and mid-slide saves");
}
