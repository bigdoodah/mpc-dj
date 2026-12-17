#define _POSIX_C_SOURCE 200809L
#include "../native/browser.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/stat.h>

static void expect(vs_browser_t *b,const char *key,const char *text){
    char value[512]={0};
    const struct timespec delay={0,10000000};
    for(int i=0;i<200;i++){
        vs_browser_get(b,key,value,sizeof value);
        if(!strcmp(value,text))return;
        nanosleep(&delay,NULL);
    }
    fprintf(stderr,"%s: expected '%s', got '%s'\n",key,text,value);
    assert(0);
}
static int load(void *ctx,int slot,const char *path){
    (void)ctx;
    assert(slot==0 && (strstr(path,"/data/UserData/Crate/skip.wav") || strstr(path,"/nvme/live.wav") || strstr(path,"/storage/key.wav") || strstr(path,"/media/az01-internal/other.wav") || strstr(path,"/sdcard/card.wav")));
    return 1;
}
int main(int argc,char **argv){
    assert(argc==2 && chdir(argv[1])==0);
    vs_browser_t *b=vs_browser_create("samples",load,NULL);
    assert(b);
    expect(b,"browse_status","No demo audio - choose INTERNAL or USB/SD");
    vs_browser_set(b,"browse_source","Internal",0);
    expect(b,"browse_row1","User Data  1D 0A");
    expect(b,"browse_row2","NVMe  0D 1A");
    expect(b,"browse_row3","Storage  same as 2"); /* /storage aliases /nvme. */
    vs_browser_set(b,"browse_quick1","On",0);
    expect(b,"browse_row1","/ Crate");
    expect(b,"browse_row2","—"); /* Link out of storage is hidden. */
    vs_browser_set(b,"browse_quick1","On",0);
    expect(b,"browse_row1","skip.wav");
    vs_browser_set(b,"browse_load","On",0);
    expect(b,"browse_status","Loaded slot 1: skip.wav");
    vs_browser_set(b,"browse_pin","On",0);
    expect(b,"browse_status","Folder pinned");
    vs_browser_set(b,"browse_up","On",0);
    expect(b,"browse_row1","/ Crate");
    vs_browser_set(b,"browse_up","On",0);
    expect(b,"browse_row2","NVMe  0D 1A");
    vs_browser_set(b,"browse_quick2","On",0);
    expect(b,"browse_row1","live.wav");
    vs_browser_set(b,"browse_load","On",0);
    expect(b,"browse_status","Loaded slot 1: live.wav");
    vs_browser_set(b,"browse_source","Removable",0);
    expect(b,"browse_row1","usb.wav");
    vs_browser_set(b,"browse_favorite","On",0);
    expect(b,"browse_row1","skip.wav");
    assert(rename("data/UserData","data/offline")==0);
    vs_browser_set(b,"browse_source","Internal",0);
    expect(b,"browse_row1","User Data  missing");
    assert(rename("nvme","nvme-offline")==0);
    vs_browser_set(b,"browse_source","Internal",0);
    expect(b,"browse_row2","NVMe  missing");
    /* Empty NVMe placeholder must not hide independent Key 37 storage. */
    assert(!unlink("storage") && !unlink("media/az01-internal"));
    assert(!mkdir("nvme",0700) && !mkdir("storage",0700));
    assert(!rename("nvme-offline/live.wav","storage/key.wav"));
    vs_browser_set(b,"browse_source","Internal",0);
    expect(b,"browse_row2","NVMe  empty");
    expect(b,"browse_row3","Storage  0D 1A");
    vs_browser_set(b,"browse_quick3","On",0);
    expect(b,"browse_row1","key.wav");
    vs_browser_set(b,"browse_load","On",0);
    expect(b,"browse_status","Loaded slot 1: key.wav");
    assert(!mkdir("media/az01-internal",0700) && !mkdir("sdcard",0700));
    assert(!rename("data/offline/Crate/skip.wav","media/az01-internal/other.wav"));
    assert(!rename("media/usb.wav","sdcard/card.wav"));
    vs_browser_set(b,"browse_up","On",0);
    expect(b,"browse_row4","Akai Internal  0D 1A");
    expect(b,"browse_row5","SD Card  0D 1A");
    vs_browser_set(b,"browse_quick4","On",0);
    expect(b,"browse_row1","other.wav");
    vs_browser_set(b,"browse_load","On",0);
    expect(b,"browse_status","Loaded slot 1: other.wav");
    vs_browser_set(b,"browse_up","On",0);
    expect(b,"browse_row5","SD Card  0D 1A");
    vs_browser_set(b,"browse_quick5","On",0);
    expect(b,"browse_row1","card.wav");
    vs_browser_set(b,"browse_load","On",0);
    expect(b,"browse_status","Loaded slot 1: card.wav");
    assert(!rename("sdcard/card.wav","sdcard/note.txt"));
    if(geteuid()!=0)assert(!chmod("storage",0000));
    vs_browser_set(b,"browse_up","On",0);
    expect(b,"browse_row5","SD Card  1 hidden");
    if(geteuid()!=0){
        expect(b,"browse_row3","Storage  denied");
        assert(!chmod("storage",0700));
        vs_browser_set(b,"browse_source","Internal",0);
        expect(b,"browse_row3","Storage  0D 1A");
        puts("PASS: permission denial, filtered file and rescan after restoring access.");
    }
    vs_browser_destroy(b);
    puts("PASS: empty NVMe placeholder, separate Storage, Akai Internal and SD Card.");
    puts("PASS: Key 37 User Data and Live III roots, alias reporting, path boundaries, favorites, USB, and missing storage.");
    return 0;
}
