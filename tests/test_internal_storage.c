#define _POSIX_C_SOURCE 200809L
#include "../native/browser.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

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
    assert(slot==0 && (strstr(path,"/data/UserData/Crate/skip.wav") || strstr(path,"/nvme/live.wav")));
    return 1;
}
int main(int argc,char **argv){
    assert(argc==2 && chdir(argv[1])==0);
    vs_browser_t *b=vs_browser_create("samples",load,NULL);
    assert(b);
    expect(b,"browse_status","No demo audio - choose INTERNAL or USB/SD");
    vs_browser_set(b,"browse_source","Internal",0);
    expect(b,"browse_row1","/ User Data");
    expect(b,"browse_row2","/ NVMe");
    expect(b,"browse_row3","—"); /* /storage aliases /nvme. */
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
    expect(b,"browse_row2","/ NVMe");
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
    expect(b,"browse_row1","live.wav"); /* One remaining root opens directly. */
    assert(rename("nvme","nvme-offline")==0);
    vs_browser_set(b,"browse_source","Internal",0);
    expect(b,"browse_status","No readable internal storage");
    vs_browser_destroy(b);
    puts("PASS: Key 37 User Data and Live III roots, alias deduplication, path boundaries, favorites, USB, and missing storage.");
    return 0;
}
