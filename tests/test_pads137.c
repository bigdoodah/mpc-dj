#define main legacy_main
#include "test_touch_midi.c"
#undef main
#include "param_table.h"
static void get(Effect*e,int i,char*b){memset(b,0,32);T(e->dispatch(e,7,i,0,b,0));}
static void check(Effect*e,int i,const char*s){char b[32];get(e,i,b);if(!strstr(b,s))fprintf(stderr,"got %s expected %s\n",b,s);T(strstr(b,s));}
static void hit(Effect*e,int n){
 unsigned char m[]={0x90,n,100};cc(e,m);pump(e);m[0]=0x80;cc(e,m);pump(e);
}
int main(int argc,char**argv){
 T(argc==3);void*lib=dlopen(argv[1],RTLD_NOW);T(lib);
 Effect*(*factory)(Master)=dlsym(lib,"VSTPluginMain");T(factory);
 Effect*e=factory(host),*r=factory(host);T(e&&r);
 e->dispatch(e,0,0,0,NULL,0);wait_ms(140);
 char names[56][32];int id[56]={0};
 for(int i=0;i<VS_PARAM_COUNT;i++){
    int k;if(sscanf(VS_PARAMS[i].key,"pattern_tap%d",&k)==1){T(k>=0&&k<=55);id[k]=i;}
 }
 for(int k=0;k<56;k++){
    T(id[k]);e->set(e,id[k],1);pump(e);get(e,204,names[k]);T(k==0||strcmp(names[k],"Manual"));
 }
 e->set(e,id[55],1);pump(e);
 e->set(e,139,1);pump(e);e->set(e,139,0);pump(e);
 for(int k=0;k<8;k++){e->set(e,k<4?85+k:182+k-4,1);pump(e);}
 e->set(e,83,1);pump(e);e->set(e,83,0);pump(e);
 e->set(e,82,1);pump(e);e->set(e,30,1);pump(e);
 e->set(e,3,.5f);pump(e);e->set(e,3,1);pump(e);e->set(e,3,0);pump(e);
 e->set(e,248,1);hit(e,70);check(e,287,"Lower octave");hit(e,24);check(e,287,"24-87");
 for(int j=0;j<4;j++){
    e->set(e,251+j,1);
    for(int i=0;i<16;i++){char s[32];snprintf(s,sizeof s,"%c%02d    %d",'A'+j,i+1,24+16*j+i);check(e,271+i,s);}
 }
 for(int k=0;k<64;k++){
    hit(e,24+k);int num=k<8?0:k==12?0:k<16?k-7:k==16?5:k-8;
    if(k!=12)check(e,204,names[num]);
 }
 e->set(e,288,1);hit(e,87);check(e,287,"D16");e->set(e,250,1);
 e->set(e,270,1);hit(e,24);check(e,287,"used by A01");hit(e,89);check(e,286,"89");
 e->set(e,249,1);wait_ms(250);check(e,287,"Default saved");
 Effect*f=factory(host);f->set(f,254,1);check(f,286,"89");hit(f,89);check(f,204,"Grand Finale");
 f->dispatch(f,1,0,0,NULL,0);
 e->dispatch(e,1,0,0,NULL,0);
 FILE*in=fopen(argv[2],"rb");T(in);unsigned char m[3];int n=0;
 while(fread(m,1,3,in)==3){
   T(m[0]==0xbf);
   if(n<57){
     int k=n==56?55:n;
     T(m[1]==118&&m[2]==(k+1+64*(n%2)));
     cc(r,m);pump(r);check(r,204,names[k]);
   }else if(n<59){
     T(m[1]==119&&m[2]==(n==57?127:0));cc(r,m);pump(r);check(r,139,n==57?"On":"Off");
   }else if(n<67){T(m[1]==(n<63?114+n-59:90+n-63));}
   else{
     int extra[]={57,58,59,60,62,63,61};
     T(n<74&&m[1]==118&&(m[2]&63)==extra[n-67]);cc(r,m);pump(r);
     if(n==67||n==68)check(r,83,n==67?"On":"Off");
     if(n>=71)check(r,3,n==71?"45":n==72?"78":"33");
   }
   n++;
 }
 fclose(in);T(n==74);r->dispatch(r,1,0,0,NULL,0);dlclose(lib);
 puts("PASS 55 presets, stop cuts, retrigger, cut edges, 8 cues, 64 pad map, check/edit, collision, overflow, default reload and no physical echo");
 return 0;
}
