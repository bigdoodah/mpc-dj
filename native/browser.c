#define _XOPEN_SOURCE 700
#include "browser.h"
#ifdef __linux__
#include <sys/resource.h>
#endif
#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdint.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif
#define VS_LIST_LIMIT 256
#define VS_ROWS 6
#define VS_QUEUE_LIMIT 24
#define VS_RECENTS 18

typedef struct {char name[256]; int directory; int location;} item_t;
typedef enum {OP_SCAN,OP_SOURCE,OP_UP,OP_OPEN,OP_BACK,OP_NEXT,OP_LOAD,OP_QUICK,OP_AUDITION,OP_STOP_AUDITION,OP_PIN,OP_FAVORITE,OP_BANK_SAVE,OP_BANK_LOAD,OP_RESTORE_SLOT,OP_INTERNAL_ROOT,OP_UNLINK} op_t;
typedef struct {op_t op;int slot;int source;char *path;} job_t;
struct vs_browser {
    pthread_mutex_t mu;
    pthread_cond_t cond;
    pthread_t worker;
    int running,stop;
    job_t queue[VS_QUEUE_LIMIT];int q_head,q_size;
    item_t items[VS_LIST_LIMIT];int count,page,selected,source;
    char samples[PATH_MAX],root[PATH_MAX],cwd[PATH_MAX],status[128];
    char bankroot[PATH_MAX],bankstatus[128];
    char last_folder[3][PATH_MAX],favorite[PATH_MAX];
    int last_source,favorite_source;
    char recent[VS_RECENTS][PATH_MAX];int n_recent;
    unsigned revision;
    vs_browser_load_fn load;vs_browser_sources_fn sources;void *context;
};
static int within(const char *root,const char *path){
    size_t r=strlen(root);
    return r && (!strcmp(root,path) || (!strncmp(root,path,r) && (root[r-1]=='/'||path[r]=='/')));
}
#ifdef VS_ARM64_FALLBACK
/* ABI-neutral file type checks for a cross build without an AArch64 glibc sysroot.
   realpath() boundary checks are still performed by callers. */
static int path_dir(const char *path){DIR *d=opendir(path); if (!d) return 0; closedir(d); return 1;}
static int path_file(const char *path){if(path_dir(path))return 0; FILE *f=fopen(path,"rb"); if(!f)return 0; fclose(f);return 1;}
#else
static int path_dir(const char *path){struct stat st;return stat(path,&st)==0 && S_ISDIR(st.st_mode);}
static int path_file(const char *path){struct stat st;return stat(path,&st)==0 && S_ISREG(st.st_mode);}
#endif
static int good_file(const char *name){
    const char *p=strrchr(name,'.');if(!p)return 0;
    /* Compressed formats use the bundled offline decoder. */
#ifdef VS_ENABLE_FFMPEG
    const char *const ext[]={".wav",".wave",".mp3",".flac",".m4a",".aac",".aif",".aiff",".ogg",".opus",".wma",".mp4",".caf"};
#else
    const char *const ext[]={".wav",".wave"};
#endif
    for(unsigned i=0;i<sizeof(ext)/sizeof(*ext);i++)if(!strcasecmp(p,ext[i]))return 1;
    return 0;
}
static int compare_item(const void *a,const void *b){
    const item_t *x=a,*y=b;
    if(x->directory!=y->directory)return y->directory-x->directory;
    return strcasecmp(x->name,y->name);
}
static void queue_op(vs_browser_t*b,op_t op,int source,int slot){
    pthread_mutex_lock(&b->mu);
    if(b->q_size<VS_QUEUE_LIMIT){
        b->queue[(b->q_head+b->q_size)%VS_QUEUE_LIMIT]=(job_t){op,slot,source,NULL};
        b->q_size++;pthread_cond_signal(&b->cond);
    }else snprintf(b->status,sizeof b->status,"Too many commands; try again");
    pthread_mutex_unlock(&b->mu);
}
static int join_path(char*out,size_t n,const char*base,const char*name){
    int written=snprintf(out,n,"%s/%s",base,name);
    return written>0 && (size_t)written<n;
}
#ifndef VS_TEST_STORAGE_PREFIX
#define VS_TEST_STORAGE_PREFIX ""
#endif
static const struct {const char *path,*label;} internal_places[]={
    {VS_TEST_STORAGE_PREFIX "/data/UserData","User Data"},
    {VS_TEST_STORAGE_PREFIX "/nvme","NVMe"},
    {VS_TEST_STORAGE_PREFIX "/storage","Storage"},
    {VS_TEST_STORAGE_PREFIX "/media/az01-internal","Akai Internal"},
    {VS_TEST_STORAGE_PREFIX "/sdcard","SD Card"},
    {VS_TEST_STORAGE_PREFIX "/media","Media"},
};
#define VS_INTERNAL_COUNT ((int)(sizeof internal_places / sizeof *internal_places))

/* Capture the specific file/folder when a touchscreen row is tapped.
 * Otherwise rapid paging can load a DIFFERENT row by the time the worker runs. */
static void queue_quick(vs_browser_t*b,int row,int slot){
    pthread_mutex_lock(&b->mu);
    int index=row?b->page*VS_ROWS+row-1:b->selected;
    char path[PATH_MAX]={0};int source=b->source;
    if(!row&&(index<0||index>=b->count||b->items[index].directory||(source==1&&!b->cwd[0]))){
        strcpy(b->status,"Select audio in Import");++b->revision;pthread_mutex_unlock(&b->mu);return;
    }
    if(index>=0&&index<b->count){
        if(source==1&&!b->cwd[0]){
            int location=b->items[index].location;
            if(b->q_size<VS_QUEUE_LIMIT){
                b->queue[(b->q_head+b->q_size)%VS_QUEUE_LIMIT]=(job_t){OP_INTERNAL_ROOT,slot,location,NULL};
                b->q_size++;pthread_cond_signal(&b->cond);
            }
        }else if(source==3 && index<b->n_recent)snprintf(path,sizeof path,"%s",b->recent[index]);
        else{
            size_t len=strlen(b->cwd),name_len=strlen(b->items[index].name);
            if(len+name_len+2<=sizeof path){
                memcpy(path,b->cwd,len);path[len]='/';
                memcpy(path+len+1,b->items[index].name,name_len+1);
            }
        }
        b->selected=index; ++b->revision;
    }
    char *copy=path[0]?strdup(path):NULL;
    if(copy&&b->q_size<VS_QUEUE_LIMIT){
        b->queue[(b->q_head+b->q_size)%VS_QUEUE_LIMIT]=(job_t){OP_QUICK,slot,source,copy};
        b->q_size++;pthread_cond_signal(&b->cond);
    }else{
        free(copy);
        if(!row){strcpy(b->status,"Busy - retry assign");++b->revision;}
    }
    pthread_mutex_unlock(&b->mu);
}

static int readable_root(const char *path,char out[PATH_MAX]){
    if(!realpath(path,out)||!strcmp(out,"/"))return 0;
    DIR *dir=opendir(out);
    if(!dir)return 0;
    closedir(dir);
    return 1;
}
static int internal_root(int index,char out[PATH_MAX]){
    return index>=0&&index<VS_INTERNAL_COUNT&&readable_root(internal_places[index].path,out);
}
/* D1: always show each probe, even if it fails. No I/O on the audio thread. */
static const char *reason(int e){
    return e==ENOENT?"missing":e==EACCES||e==EPERM?"denied":e==ENOTDIR?"not dir":"error";
}
static void show_internal_locations(vs_browser_t*b){
    item_t rows[VS_INTERNAL_COUNT]={0};
    char roots[VS_INTERNAL_COUNT][PATH_MAX]={{0}};
    for(int i=0;i<VS_INTERNAL_COUNT;i++){
        char info[48]={0};
        rows[i].location=i;
        errno=0;
        if(!internal_root(i,roots[i])){
            snprintf(info,sizeof info,"%s",reason(errno));roots[i][0]=0;
        }else{
            for(int j=0;j<i;j++)if(!strcmp(roots[i],roots[j])){
                snprintf(info,sizeof info,"same as %d",j+1);break;
            }
            if(!info[0]){
                DIR *d=opendir(roots[i]);
                if(!d)snprintf(info,sizeof info,"%s",reason(errno));
                else{
                    int folders=0,audio=0,other=0,seen=0;
                    while(seen<512){
                        errno=0;
                        struct dirent *e=readdir(d);
                        if(!e){if(errno)snprintf(info,sizeof info,"%s",reason(errno));break;}
                        if(e->d_name[0]=='.')continue;
                        seen++;
                        char path[PATH_MAX],res[PATH_MAX];
                        if(!join_path(path,sizeof path,roots[i],e->d_name)||!realpath(path,res)||!within(roots[i],res)){other++;continue;}
                        if(path_dir(res))folders++;
                        else if(good_file(e->d_name)&&path_file(res))audio++;
                        else other++;
                    }
                    closedir(d);
                    if(!info[0]){
                        if(!seen)strcpy(info,"empty");
                        else if(!folders&&!audio)snprintf(info,sizeof info,"%d hidden",other);
                        else snprintf(info,sizeof info,"%dD %dA%s",folders,audio,seen==512?"+":"");
                    }
                }
            }
        }
        snprintf(rows[i].name,sizeof rows[i].name,"%s  %s",internal_places[i].label,info);
    }
    pthread_mutex_lock(&b->mu);
    b->root[0]=b->cwd[0]=0;
    b->source=b->last_source=1;
    b->count=VS_INTERNAL_COUNT;b->page=0;b->selected=0;
    memcpy(b->items,rows,sizeof rows);
    strcpy(b->status,"D=folders  A=audio");
    ++b->revision;
    pthread_mutex_unlock(&b->mu);
}
static void choose_root(vs_browser_t*b,int source,const char *preferred,char *out){
    out[0]=0;
    if(source==0)snprintf(out,PATH_MAX,"%s",b->samples);
    else if(source==2){if(!readable_root(VS_TEST_STORAGE_PREFIX "/media",out))out[0]=0;}
    else if(source==1&&preferred&&preferred[0]){
        char candidate[PATH_MAX];
        for(int i=0;i<VS_INTERNAL_COUNT;i++){
            if(internal_root(i,candidate)&&within(candidate,preferred)){
                /* Retain the narrowest boundary for nested mount aliases. */
                if(strlen(candidate)>strlen(out))snprintf(out,PATH_MAX,"%s",candidate);
            }
        }
    }
}
static void save_places(vs_browser_t*);
static void scan_path(vs_browser_t*b,const char *desired_root,const char *desired_dir,int source){
    item_t found[VS_LIST_LIMIT];int count=0,truncated=0;
    char root[PATH_MAX],dir[PATH_MAX],note[128];
    if(!desired_root[0]||!realpath(desired_root,root)||!realpath(desired_dir,dir)||!within(root,dir)||!path_dir(dir)){
        pthread_mutex_lock(&b->mu);
        snprintf(b->status,sizeof b->status,"Storage not available");
        pthread_mutex_unlock(&b->mu);return;
    }
    DIR*d=opendir(dir);
    if(!d){pthread_mutex_lock(&b->mu);snprintf(b->status,sizeof b->status,"Cannot open folder");pthread_mutex_unlock(&b->mu);return;}
    struct dirent *e;
    while((e=readdir(d))!=NULL){
        if(e->d_name[0]=='.')continue;
        /* Banks have a dedicated UI; omit this internal folder from the
         * regular Samples directory list to avoid confusing file browsing. */
        if(source==0 && !strcmp(dir,b->samples) && !strcmp(e->d_name,"Banks"))continue;
        char joined[PATH_MAX],resolved[PATH_MAX];
        if(!join_path(joined,sizeof joined,dir,e->d_name)||!realpath(joined,resolved)||!within(root,resolved)||(!path_dir(resolved) && !path_file(resolved)))continue;
        int folder=path_dir(resolved);
        if(!folder&&(!path_file(resolved)||!good_file(e->d_name)))continue;
        if(count>=VS_LIST_LIMIT){truncated=1;continue;}
        found[count].directory=folder;found[count].location=-1;
        snprintf(found[count].name,sizeof found[count].name,"%s",e->d_name);
        count++;
    }
    closedir(d);qsort(found,(size_t)count,sizeof(*found),compare_item);
    if(!count && source==0)snprintf(note,sizeof note,"No demo audio - choose INTERNAL or USB/SD");
    else if(!count)snprintf(note,sizeof note,"Folder empty; choose another folder");
    else snprintf(note,sizeof note,"%d entries%s",count,truncated?" (list capped)":"");
    pthread_mutex_lock(&b->mu);
    b->count=count;b->page=0;b->selected=count?0:-1;b->source=source;
    snprintf(b->root,sizeof b->root,"%s",root);
    snprintf(b->cwd,sizeof b->cwd,"%s",dir);
    if(source>=0 && source<3){snprintf(b->last_folder[source],PATH_MAX,"%s",dir);b->last_source=source;}
    memcpy(b->items,found,(size_t)count*sizeof(item_t));
    snprintf(b->status,sizeof b->status,"%s",note);
    ++b->revision;
    pthread_mutex_unlock(&b->mu);
    save_places(b);
}
/* Bank storage stays next to samples when writable so the plugin + Banks/
 * folder can be copied together. A writable internal-drive fallback is used
 * on read-only plugin volumes. Neither location is inside an MPC .xpj file. */
static int ensure_dir(const char *p){
    if(mkdir(p,0755)==0 || errno==EEXIST)return path_dir(p);
    return 0;
}
static int setup_bankroot(vs_browser_t *b){
    char path[PATH_MAX];const char *override=getenv("VS_BANK_ROOT");
    if(override && override[0]=='/' && ensure_dir(override)){
        snprintf(b->bankroot,sizeof b->bankroot,"%s",override);return 1;
    }
    /* Prefer persistent internal storage so plugin updates do not erase banks. */
#ifdef VS_RAW_EXPERIMENT
    const char *alternates[]={"/nvme/VinylScratchG2RawTouchBanks","/storage/VinylScratchG2RawTouchBanks",NULL};
#else
    const char *alternates[]={"/nvme/VinylScratchG2Banks","/storage/VinylScratchG2Banks",NULL};
#endif
    for(int i=0;alternates[i];i++)if(ensure_dir(alternates[i])){
        snprintf(b->bankroot,sizeof b->bankroot,"%s",alternates[i]);return 1;
    }
    int n=snprintf(path,sizeof path,"%s/Banks",b->samples);
    if(n>0 && (size_t)n<sizeof path && ensure_dir(path)){
        snprintf(b->bankroot,sizeof b->bankroot,"%s",path);return 1;
    }
    return 0;
}
/* A single favorite and each drive's last folder. This file lives with
 * browser metadata, not in the source audio folder. Paths are revalidated. */
static void save_places(vs_browser_t*b){
    if(!b->bankroot[0])return;
    char path[PATH_MAX],tmp[PATH_MAX];
    if(!join_path(path,sizeof path,b->bankroot,"places.txt") ||
       !join_path(tmp,sizeof tmp,b->bankroot,"places-XXXXXX"))return;
    int fd=mkstemp(tmp);
    if(fd<0)return;
    FILE *f=fdopen(fd,"w");
    if(!f){close(fd);unlink(tmp);return;}
    fprintf(f,"%d %d\n",b->last_source,b->favorite_source);
    for(int i=0;i<3;i++)fprintf(f,"%s\n",strchr(b->last_folder[i],'\n')?"":b->last_folder[i]);
    fprintf(f,"%s\n",strchr(b->favorite,'\n')?"":b->favorite);
    if(fclose(f)==0)rename(tmp,path);
    unlink(tmp);
}
static void load_places(vs_browser_t*b){
    char path[PATH_MAX],line[PATH_MAX+4];
    if(!b->bankroot[0]||!join_path(path,sizeof path,b->bankroot,"places.txt"))return;
    FILE *f=fopen(path,"r");if(!f)return;
    int last=0,fav=0;
    if(fgets(line,sizeof line,f)&&sscanf(line,"%d %d",&last,&fav)==2 && last>=0&&last<3&&fav>=0&&fav<3){
        b->last_source=last;b->favorite_source=fav;
        for(int i=0;i<4&&fgets(line,sizeof line,f);i++){
            line[strcspn(line,"\r\n")]=0;
            if(line[0]=='/'&&strlen(line)<PATH_MAX)
                memcpy(i<3?b->last_folder[i]:b->favorite,line,strlen(line)+1);
        }
    }
    fclose(f);
}
static void browse_status(vs_browser_t*b,const char*status){
    pthread_mutex_lock(&b->mu);
    snprintf(b->status,sizeof b->status,"%.127s",status);
    ++b->revision;
    pthread_mutex_unlock(&b->mu);
}
static void set_bankstatus(vs_browser_t *b,const char *msg){
    pthread_mutex_lock(&b->mu);
    snprintf(b->bankstatus,sizeof b->bankstatus,"%.127s",msg);
    pthread_mutex_unlock(&b->mu);
}
static void bank_path(vs_browser_t*b,int bank,char*out,size_t n){
    char tail[32];snprintf(tail,sizeof tail,"Bank%02d",bank);
    if(!join_path(out,n,b->bankroot,tail))out[0]=0;
}
static int find_bank_file(vs_browser_t*b,int bank,int slot,char*out,size_t n){
    if(bank<1||bank>16||slot<0||slot>=8||!b->bankroot[0])return 0;
    char dir[PATH_MAX],prefix[24];bank_path(b,bank,dir,sizeof dir);
    snprintf(prefix,sizeof prefix,"slot%02d.",slot+1);
    DIR *d=opendir(dir);if(!d)return 0;
    struct dirent *e;int found=0;
    while((e=readdir(d))){
        if(strncmp(e->d_name,prefix,strlen(prefix)) || !good_file(e->d_name))continue;
        char path[PATH_MAX];
        if(join_path(path,sizeof path,dir,e->d_name)&&path_file(path)){
            snprintf(out,n,"%s",path);found=1;break;
        }
    }
    closedir(d);return found;
}
static int copy_bounded(const char*src,const char*dst){
    FILE*in=fopen(src,"rb");if(!in)return 0;
    FILE*out=fopen(dst,"wb");if(!out){fclose(in);return 0;}
    int ok=1;size_t total=0;
    unsigned char chunk[65536];size_t got;
    while((got=fread(chunk,1,sizeof chunk,in))!=0){
        total+=got;if(total>128u*1024u*1024u || fwrite(chunk,1,got,out)!=got){ok=0;break;}
    }
    if(ferror(in)||fflush(out)||ferror(out))ok=0;
    if(fclose(out)!=0)ok=0;
    fclose(in);
    if(!ok)unlink(dst);
    return ok;
}
static void empty_bank_dir(const char *dir){
    DIR*d=opendir(dir);if(!d)return;
    struct dirent*e;char target[PATH_MAX];
    while((e=readdir(d)))if(strcmp(e->d_name,".")&&strcmp(e->d_name,"..")){
        if(join_path(target,sizeof target,dir,e->d_name))unlink(target);
    }
    closedir(d);rmdir(dir);
}
static void save_bank(vs_browser_t*b,int bank){
    if(!b->bankroot[0]||!b->sources){set_bankstatus(b,"Banks folder is not writable");return;}
    char paths[8][4096]={{0}};
    b->sources(b->context,paths);
    char dest[PATH_MAX],stage[PATH_MAX],backup[PATH_MAX];
    bank_path(b,bank,dest,sizeof dest);
    int n=snprintf(stage,sizeof stage,"%s/.Bank%02d_tmp_XXXXXX",b->bankroot,bank);
    if(n<=0||(size_t)n>=sizeof stage||!mkdtemp(stage)){
        set_bankstatus(b,"Cannot create bank folder");return;
    }
    int copies=0,failed=0;
    for(int slot=0;slot<8;slot++){
        const char *src=paths[slot];const char*ext=strrchr(src,'.');
        if(!src[0])continue;
        if(!path_file(src)||!good_file(src)||!ext){failed++;continue;}
        char out[PATH_MAX],file[80];snprintf(file,sizeof file,"slot%02d%s",slot+1,ext);
        if(!join_path(out,sizeof out,stage,file)||!copy_bounded(src,out)){failed++;continue;}
        copies++;
    }
    if(!copies||failed){empty_bank_dir(stage);set_bankstatus(b,"Pack failed: missing/large source");return;}
    /* Atomic replacement: keep the old bank until the new staging directory is ready. */
    char backup_name[48];snprintf(backup_name,sizeof backup_name,".Bank%02d_previous",bank);
    if(!join_path(backup,sizeof backup,b->bankroot,backup_name)){empty_bank_dir(stage);return;}
    empty_bank_dir(backup);
    int had_old=path_dir(dest);
    if(had_old && rename(dest,backup)!=0){empty_bank_dir(stage);set_bankstatus(b,"Cannot replace bank");return;}
    if(rename(stage,dest)!=0){
        if(had_old)rename(backup,dest);
        empty_bank_dir(stage);set_bankstatus(b,"Pack failed at commit");return;
    }
    if(had_old)empty_bank_dir(backup);
    char status[128];snprintf(status,sizeof status,"Packed Bank %02d (%d slots)",bank,copies);
    set_bankstatus(b,status);
}
static void load_bank(vs_browser_t*b,int bank){
    if(!b->bankroot[0]){set_bankstatus(b,"No Banks folder");return;}
    int loaded=0,failed=0;
    for(int slot=0;slot<8;slot++){
        char file[PATH_MAX];
        if(find_bank_file(b,bank,slot,file,sizeof file)){
            if(b->load&&b->load(b->context,slot,file)>0)loaded++;
            else failed++;
        }else if(b->load)b->load(b->context,slot,NULL); /* clear stale slot */
    }
    char status[128];snprintf(status,sizeof status,"Bank %02d: %d loaded, %d failed",bank,loaded,failed);
    set_bankstatus(b,status);
}
static void restore_slot(vs_browser_t*b,int slot,const char*path,int bank){
    char fallback[PATH_MAX];const char*chosen=path;
    if(!chosen || !chosen[0] || !path_file(chosen) || !good_file(chosen)){
        if(find_bank_file(b,bank,slot,fallback,sizeof fallback))chosen=fallback;
        else chosen=NULL;
    }
    if(!b->load||b->load(b->context,slot,chosen)<=0){
        if(chosen)b->load(b->context,slot,NULL);
        set_bankstatus(b,"Recall: some samples unavailable");
    }
}
/* Recent files are stored by absolute path in the bank folder, not alongside
 * plugin binaries. No disk access or directory traversal on the audio thread. */
static void save_recent(vs_browser_t*b){
    if(!b->bankroot[0])return;
    char path[PATH_MAX],tmp[PATH_MAX];
    if(!join_path(path,sizeof path,b->bankroot,"vinyl-recent.txt") ||
       !join_path(tmp,sizeof tmp,b->bankroot,".vinyl-recent.tmp"))return;
    FILE*f=fopen(tmp,"wb");if(!f)return;
    for(int i=0;i<b->n_recent;i++)fprintf(f,"%s\n",b->recent[i]);
    if(fclose(f)==0)rename(tmp,path);else unlink(tmp);
}
static void load_recent(vs_browser_t*b){
    if(!b->bankroot[0])return;
    char path[PATH_MAX];if(!join_path(path,sizeof path,b->bankroot,"vinyl-recent.txt"))return;
    FILE*f=fopen(path,"rb");if(!f)return;
    char line[PATH_MAX];
    while(b->n_recent<VS_RECENTS&&fgets(line,sizeof line,f)){
        line[strcspn(line,"\r\n")]=0;
        if(line[0]=='/'&&path_file(line)&&good_file(line))
            snprintf(b->recent[b->n_recent++],PATH_MAX,"%s",line);
    }
    fclose(f);
}
static void add_recent(vs_browser_t*b,const char*path){
    if(!path||!*path||path[0]!='/'||!path_file(path))return;
    int at=-1;for(int i=0;i<b->n_recent;i++)if(!strcmp(path,b->recent[i])){at=i;break;}
    if(at<0){if(b->n_recent<VS_RECENTS)b->n_recent++;at=b->n_recent-1;}
    for(int i=at;i>0;i--)memcpy(b->recent[i],b->recent[i-1],PATH_MAX);
    snprintf(b->recent[0],PATH_MAX,"%s",path);
    save_recent(b);
}
static void scan_recent(vs_browser_t*b){
    item_t entries[VS_RECENTS];int n=0;
    for(int i=0;i<b->n_recent;i++)if(path_file(b->recent[i])&&good_file(b->recent[i])){
        if(i!=n)memcpy(b->recent[n],b->recent[i],PATH_MAX);
        const char*base=strrchr(b->recent[n],'/');
        entries[n].location=-1;
        snprintf(entries[n].name,sizeof entries[n].name,"%.255s",base?base+1:b->recent[n]);
        entries[n].directory=0;n++;
    }
    b->n_recent=n;
    pthread_mutex_lock(&b->mu);
    b->source=3;b->count=n;b->selected=n?0:-1;b->page=0;
    memcpy(b->items,entries,(size_t)n*sizeof(item_t));
    snprintf(b->status,sizeof b->status,n?"Select, then Audition or Load":"No recent audio yet");
    ++b->revision;
    pthread_mutex_unlock(&b->mu);
}
static int load_selected_audio(vs_browser_t*b,const char*path,int slot,const char*name){
    pthread_mutex_lock(&b->mu);
    snprintf(b->status,sizeof b->status,"Loading %.88s",name);
    ++b->revision;
    pthread_mutex_unlock(&b->mu);
    int ok=b->load?b->load(b->context,slot,path):0;
    if(ok>0)add_recent(b,path);
    pthread_mutex_lock(&b->mu);
    if(ok>0&&slot>=8)snprintf(b->status,sizeof b->status,"Assigned A%02d",slot-7);
    else if(ok>0)snprintf(b->status,sizeof b->status,"Loaded slot %d: %.85s",slot+1,name);
    else if(ok<0)snprintf(b->status,sizeof b->status,"Decoder file missing");
    else snprintf(b->status,sizeof b->status,"Could not decode %.100s",name);
    ++b->revision;
    pthread_mutex_unlock(&b->mu);
    return ok;
}
static void run_job(vs_browser_t*b,job_t job){
    if(job.op==OP_UNLINK){
        int ok=b->load&&b->load(b->context,job.slot,NULL)>0;
        browse_status(b,ok?"Original cue restored":"Clear failed");return;
    }
    if(job.op==OP_BANK_SAVE){save_bank(b,job.source);return;}
    if(job.op==OP_BANK_LOAD){load_bank(b,job.source);return;}
    if(job.op==OP_RESTORE_SLOT){restore_slot(b,job.slot,job.path,job.source);return;}
    char root[PATH_MAX],cwd[PATH_MAX],name[256]={0},next[PATH_MAX],res[PATH_MAX];int selected,source,count,location=-1;
    pthread_mutex_lock(&b->mu);
    snprintf(root,sizeof root,"%s",b->root);
    snprintf(cwd,sizeof cwd,"%s",b->cwd);
    selected=b->selected;source=b->source;count=b->count;
    if(selected>=0&&selected<count){
        snprintf(name,sizeof name,"%s",b->items[selected].name);
        if(source==1&&!cwd[0])location=b->items[selected].location;
    }
    pthread_mutex_unlock(&b->mu);
    if(job.op==OP_LOAD&&job.slot>=8&&(!name[0]||location>=0)){
        browse_status(b,"Select audio in Import");return;
    }
    if(source==1&&!cwd[0]&&job.op==OP_AUDITION){browse_status(b,"Choose a folder first");return;}
    if(job.op==OP_INTERNAL_ROOT || (location>=0&&(job.op==OP_OPEN||job.op==OP_LOAD))){
        if(internal_root(job.op==OP_INTERNAL_ROOT?job.source:location,root))scan_path(b,root,root,1);
        else browse_status(b,"Location unavailable");
        return;
    }
    if(job.op==OP_SOURCE || (source==1 && ((!cwd[0]&&job.op==OP_SCAN)||(!strcmp(cwd,root)&&job.op==OP_UP)))){
        int target=job.op==OP_SOURCE?job.source:1;
        if(target==3){scan_recent(b);return;}
        if(target==1){
            show_internal_locations(b);
            return;
        }
        choose_root(b,target,NULL,root);
        if(!root[0]){pthread_mutex_lock(&b->mu);snprintf(b->status,sizeof b->status,"Selected storage not mounted");pthread_mutex_unlock(&b->mu);return;}
        const char*last=b->last_folder[job.source];
        if(last[0]&&realpath(last,res)&&within(root,res)&&path_dir(res))scan_path(b,root,res,job.source);
        else scan_path(b,root,root,job.source);
        return;
    }
    if(job.op==OP_STOP_AUDITION){if(b->load)b->load(b->context,-2,NULL);return;}
    if(job.op==OP_PIN){
        if(source>=0 && source<3 && cwd[0]){
            snprintf(b->favorite,sizeof b->favorite,"%s",cwd);b->favorite_source=source;
            save_places(b);browse_status(b,"Folder pinned");
        }else browse_status(b,"Open a folder to pin");
        return;
    }
    if(job.op==OP_FAVORITE){
        if(b->favorite[0]&&realpath(b->favorite,res)&&path_dir(res)){
            choose_root(b,b->favorite_source,res,root);
            if(within(root,res)){scan_path(b,root,res,b->favorite_source);return;}
        }
        browse_status(b,"No favorite available");
        return;
    }
    if(job.op==OP_SCAN){if(source==3)scan_recent(b);else scan_path(b,root,cwd,source);return;}
    if(job.op==OP_BACK||job.op==OP_NEXT){
        pthread_mutex_lock(&b->mu);
        int pages=(b->count+VS_ROWS-1)/VS_ROWS;
        if(job.op==OP_BACK&&b->page>0)b->page--;
        if(job.op==OP_NEXT&&b->page+1<pages)b->page++;
        if(b->count){b->selected=b->page*VS_ROWS;if(b->selected>=b->count)b->selected=b->count-1;}
        ++b->revision;
        pthread_mutex_unlock(&b->mu);return;
    }
    if(job.op==OP_UP){
        if(source==3){queue_op(b,OP_SOURCE,b->last_source,job.slot);return;}
        if(!strcmp(cwd,root))return;
        char *slash=strrchr(cwd,'/');if(!slash)return;
        if(slash==cwd)cwd[1]=0;else *slash=0;
        if(within(root,cwd))scan_path(b,root,cwd,source);
        return;
    }
    if(job.op==OP_QUICK&&job.path){
        /* Snapshot path is validated on worker, never inside render(). */
        if(!realpath(job.path,res)){
            if(job.slot>=8)browse_status(b,"File unavailable");
            return;
        }
        const char *base=strrchr(res,'/');base=base?base+1:res;
        if(job.slot>=8){
            if((job.source==3||within(root,res))&&path_file(res)&&good_file(base))load_selected_audio(b,res,job.slot,base);
            else browse_status(b,"Reselect file in Import");
            return;
        }
        if(!path_dir(res)&&(!path_file(res)||!good_file(base)))return;
        if(job.source!=3 && !within(root,res))return;
        if(path_dir(res)){
            if(job.source!=3)scan_path(b,root,res,job.source);
        }else browse_status(b,"Select Audition or Load");
        return;
    }
    if((job.op==OP_OPEN||job.op==OP_LOAD||job.op==OP_AUDITION)&&name[0]){
        if(source==3){
            if(selected<0||selected>=b->n_recent)return;
            snprintf(res,sizeof res,"%s",b->recent[selected]);
            if(!path_file(res)||!good_file(res))return;
        }else{
            if(!join_path(next,sizeof next,cwd,name)||!realpath(next,res)||!within(root,res))return;
            if(!path_dir(res)&&!path_file(res))return;
        }
        if(path_dir(res)){
            if(job.op==OP_OPEN||(job.op==OP_LOAD&&job.slot<8))scan_path(b,root,res,source);
            else browse_status(b,"Select an audio file");
            return;
        }
        if(job.op==OP_AUDITION&&good_file(name)){
            int ok=b->load?b->load(b->context,-1,res):0;
            browse_status(b,ok>0?"Auditioning (4 sec max)":ok<0?"Decoder file missing":"Could not audition");
        }else if(job.op==OP_LOAD&&good_file(name)){
            load_selected_audio(b,res,job.slot,name);
        }else if(job.op==OP_OPEN){
            pthread_mutex_lock(&b->mu);
            snprintf(b->status,sizeof b->status,"Select Audition or Load");
            ++b->revision;
            pthread_mutex_unlock(&b->mu);
        }
    }
}
static void *worker_main(void *arg){
#ifdef __linux__
    /* Linux nice is per thread. Never raise an inherited nice priority. */
    errno=0;
    int current=getpriority(PRIO_PROCESS,0);
    if(!errno && current<5)(void)setpriority(PRIO_PROCESS,0,5);
#endif
    vs_browser_t*b=(vs_browser_t*)arg;
    for(;;){
        pthread_mutex_lock(&b->mu);
        while(!b->stop&&!b->q_size)pthread_cond_wait(&b->cond,&b->mu);
        if(b->stop){pthread_mutex_unlock(&b->mu);break;}
        job_t job=b->queue[b->q_head];b->q_head=(b->q_head+1)%VS_QUEUE_LIMIT;b->q_size--;
        pthread_mutex_unlock(&b->mu);
        run_job(b,job);
        free(job.path);
    }
    return NULL;
}
vs_browser_t *vs_browser_create(const char *sample_directory,vs_browser_load_fn load,void *context){
    vs_browser_t*b=(vs_browser_t*)calloc(1,sizeof(*b));if(!b)return NULL;
    if(pthread_mutex_init(&b->mu,NULL)||pthread_cond_init(&b->cond,NULL)){free(b);return NULL;}
    if(sample_directory&&realpath(sample_directory,b->samples)==NULL)snprintf(b->samples,sizeof b->samples,"%s",sample_directory);
    b->source=0;b->selected=-1;b->load=load;b->context=context;
    if(setup_bankroot(b)){snprintf(b->bankstatus,sizeof b->bankstatus,"Bank folder ready");load_recent(b);load_places(b);}
    else snprintf(b->bankstatus,sizeof b->bankstatus,"Cannot write bank folder");
    snprintf(b->status,sizeof b->status,"Scanning samples...");
    if(pthread_create(&b->worker,NULL,worker_main,b)!=0){pthread_cond_destroy(&b->cond);pthread_mutex_destroy(&b->mu);free(b);return NULL;}
    b->running=1;queue_op(b,OP_SOURCE,b->last_source,0);return b;
}
void vs_browser_destroy(vs_browser_t*b){
    if(!b)return;
    pthread_mutex_lock(&b->mu);b->stop=1;pthread_cond_signal(&b->cond);pthread_mutex_unlock(&b->mu);
    if(b->running)pthread_join(b->worker,NULL);
    for(int i=0;i<b->q_size;i++)free(b->queue[(b->q_head+i)%VS_QUEUE_LIMIT].path);
    pthread_cond_destroy(&b->cond);pthread_mutex_destroy(&b->mu);free(b);
}
int vs_browser_set(vs_browser_t*b,const char*key,const char*value,int slot){
    if(!b||!key||!value)return 0;
    if(!strcmp(key,"assign_audio")&&slot>=8&&slot<16){queue_quick(b,0,slot);return 1;}
    if(!strcmp(key,"unlink_audio")&&slot>=8&&slot<16){queue_op(b,OP_UNLINK,0,slot);return 1;}
    if(!strcmp(key,"browse_source")){
        int src=!strcmp(value,"Internal")?1:!strcmp(value,"Removable")?2:!strcmp(value,"Recent")?3:0;
        queue_op(b,OP_SOURCE,src,slot);return 1;
    }
    if(!strcmp(key,"browse_cursor")){
        int target=atoi(value)-1;
        pthread_mutex_lock(&b->mu);
        if(b->count){
            if(target<0)target=0;
            if(target>=b->count)target=b->count-1;
            b->selected=target;b->page=target/VS_ROWS;++b->revision;
        }
        pthread_mutex_unlock(&b->mu);return 1;
    }
    if(!strcmp(key,"browse_audition")||!strcmp(key,"browse_audition_stop")||
        !strcmp(key,"browse_pin")||!strcmp(key,"browse_favorite")){
        if(atof(value)>.5||!strcmp(value,"On")){
            op_t action=!strcmp(key,"browse_audition")?OP_AUDITION:
                !strcmp(key,"browse_audition_stop")?OP_STOP_AUDITION:
                !strcmp(key,"browse_pin")?OP_PIN:OP_FAVORITE;
            queue_op(b,action,0,slot);
        }
        return 1;
    }
    if(!strncmp(key,"browse_quick",12)){
        char*end=NULL;long row=strtol(key+12,&end,10);
        if(end&&!*end&&row>=1&&row<=VS_ROWS){
            if(atof(value)>.5||!strcmp(value,"On"))queue_quick(b,(int)row,slot);
            return 1;
        }
    }
    if(!strncmp(key,"browse_row",10)){
        char *end;long line=strtol(key+10,&end,10);
        if(*end=='\0'&&line>=1&&line<=VS_ROWS){
            if(atof(value)>.5){pthread_mutex_lock(&b->mu);int target=b->page*VS_ROWS+(int)line-1;if(target<b->count){b->selected=target;++b->revision;}pthread_mutex_unlock(&b->mu);}
            return 1;
        }
    }
    if(!strcmp(key,"browse_up")||!strcmp(key,"browse_open")||!strcmp(key,"browse_prev")||!strcmp(key,"browse_next")||!strcmp(key,"browse_load")){
        if(atof(value)>.5||!strcmp(value,"On")){
            op_t op=!strcmp(key,"browse_up")?OP_UP:!strcmp(key,"browse_open")?OP_OPEN:!strcmp(key,"browse_prev")?OP_BACK:!strcmp(key,"browse_next")?OP_NEXT:OP_LOAD;
            if(op==OP_BACK||op==OP_NEXT){
                pthread_mutex_lock(&b->mu);
                int pages=(b->count+VS_ROWS-1)/VS_ROWS;
                if(op==OP_BACK&&b->page>0)b->page--;
                if(op==OP_NEXT&&b->page+1<pages)b->page++;
                b->selected=b->count?b->page*VS_ROWS:-1;
                if(b->selected>=b->count)b->selected=b->count-1;
                ++b->revision;
                pthread_mutex_unlock(&b->mu);
            }else queue_op(b,op,0,slot);
        }
        return 1;
    }
    return 0;
}
int vs_browser_get(vs_browser_t*b,const char*key,char*out,int n){
    if(!b||!key||!out||n<2)return 0;
    int row=0,ison=0;const char *p=NULL;
    if(!strncmp(key,"browse_row",10)){
        char*end;long val=strtol(key+10,&end,10);
        if(val>=1&&val<=VS_ROWS&&(!*end||!strcmp(end,"_on"))){row=(int)val;ison=(*end!=0);}
    }
    pthread_mutex_lock(&b->mu);
    if(row){int at=b->page*VS_ROWS+row-1;
        if(ison)p=at<b->count&&at==b->selected?"1":"0";
        else if(at<b->count){
            int z=snprintf(out,n,"%s%s",b->items[at].directory?"/ ":"",b->items[at].name);
            pthread_mutex_unlock(&b->mu);return z;
        }else p="—";
    }else if(!strcmp(key,"browse_source"))p=b->source==1?"Internal":b->source==2?"Removable":b->source==3?"Recent":"Samples";
    else if(!strcmp(key,"browse_path"))p=b->cwd[0]?b->cwd:b->source==1?"Internal locations":"Scanning...";
    else if(!strcmp(key,"browse_crumb")){
        const char*place=b->source==0?"DJ Samples":b->source==1?"DJ Internal":b->source==2?"DJ USB/SD":"DJ Recent";
        if(b->source==1&&b->cwd[0])place="DJ";
        const char*base=strrchr(b->cwd,'/');
        int z=snprintf(out,n,b->source==3||(!strcmp(b->cwd,b->root)&&b->source!=1)||!b->cwd[0]?"%s":"%s / %s",place,base?base+1:b->cwd);
        pthread_mutex_unlock(&b->mu);return z;
    }
    else if(!strcmp(key,"browse_visible_selection")){
        int i=b->selected-b->page*VS_ROWS;
        int z=snprintf(out,n,"%d",i>=0&&i<VS_ROWS&&b->selected<b->count?i+1:0);
        pthread_mutex_unlock(&b->mu);return z;
    }
    else if(!strcmp(key,"browse_cursor")){
        int z=snprintf(out,n,"%d",b->selected<0?1:b->selected+1);
        pthread_mutex_unlock(&b->mu);return z;
    }
    else if(!strcmp(key,"browse_status"))p=b->status;
    else if(!strcmp(key,"bank_status"))p=b->bankstatus;
    else if(!strcmp(key,"browse_revision")){
        int z=snprintf(out,n,"%u",b->revision);pthread_mutex_unlock(&b->mu);return z;
    }
    else if(!strcmp(key,"browse_page")){
        int pages=(b->count+VS_ROWS-1)/VS_ROWS;if(!pages)pages=1;
        int z=snprintf(out,n,"%d/%d",b->page+1,pages);pthread_mutex_unlock(&b->mu);return z;
    }else if(!strcmp(key,"browse_selected"))p=b->selected>=0&&b->selected<b->count?b->items[b->selected].name:"No file selected";
    else if(!strcmp(key,"browse_up")||!strcmp(key,"browse_open")||!strcmp(key,"browse_prev")||!strcmp(key,"browse_next")||!strcmp(key,"browse_load"))p="0";
    if(p)snprintf(out,n,"%s",p);
    pthread_mutex_unlock(&b->mu);
    return p?(int)strlen(out):0;
}

void vs_browser_set_sources_callback(vs_browser_t *b, vs_browser_sources_fn fn){
    if(!b)return;
    pthread_mutex_lock(&b->mu);b->sources=fn;pthread_mutex_unlock(&b->mu);
}
void vs_browser_save_bank(vs_browser_t*b,int bank){
    if(b&&bank>=1&&bank<=16)queue_op(b,OP_BANK_SAVE,bank,0);
}
void vs_browser_load_bank(vs_browser_t*b,int bank){
    if(b&&bank>=1&&bank<=16)queue_op(b,OP_BANK_LOAD,bank,0);
}
void vs_browser_restore_slot(vs_browser_t*b,int slot,const char*path,int bank){
    if(!b||slot<0||slot>=16||bank<0||bank>16)return;
    char *copy=path&&path[0]?strdup(path):NULL;
    if(path&&path[0]&&!copy)return;
    pthread_mutex_lock(&b->mu);
    if(b->q_size<VS_QUEUE_LIMIT){
        b->queue[(b->q_head+b->q_size)%VS_QUEUE_LIMIT]=(job_t){OP_RESTORE_SLOT,slot,bank,copy};
        b->q_size++;pthread_cond_signal(&b->cond);
    }else free(copy);
    pthread_mutex_unlock(&b->mu);
}
