/* Bundled, out-of-process FFmpeg decoder bridge for Vinyl Scratch G2.
 * SPDX-License-Identifier: MIT
 *
 * This module is MIT-licensed; the separate FFmpeg executable is a third-party
 * LGPL-2.1-or-later binary distributed with its own notices and source information.
 *
 * Runtime target: <plugin>/VST/bin/ffmpeg next to this plugin's .so; never
 * silently depend on a system-wide ffmpeg or search PATH on the MPC.
 * VS_FFMPEG_EXEC is an explicit absolute-path override for offline tests.
 * Interactive decoding runs on the browser worker. Named startup slots can
 * decode during setup. Neither path runs in the real-time render callback.
 */
#ifndef VS_DECODE_FFMPEG_H
#define VS_DECODE_FFMPEG_H
#ifdef VS_ENABLE_FFMPEG
#include <spawn.h>
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>
#include <poll.h>
#include <errno.h>
#include <fcntl.h>
#include <dlfcn.h>
#include <limits.h>
extern char **environ;

static int vs_ffmpeg_executable(char *destination, size_t capacity) {
    if (!destination || capacity < 2) return 0;
    destination[0] = '\0';
    const char *override = getenv("VS_FFMPEG_EXEC");
    /* Explicit override only for a deliberate tester/developer configuration. */
    if (override && override[0] == '/' && access(override, X_OK) == 0) {
        int n = snprintf(destination, capacity, "%s", override);
        return n > 0 && (size_t)n < capacity;
    }
    Dl_info dli = {0};
    if (!dladdr((void *)(uintptr_t)&vs_ffmpeg_executable, &dli) || !dli.dli_fname)
        return 0;
    char parent[4096];
    int n = snprintf(parent, sizeof(parent), "%s", dli.dli_fname);
    if (n <= 0 || (size_t)n >= sizeof(parent)) return 0;
    char *slash = strrchr(parent, '/');
    if (!slash) return 0;
    *slash = '\0';
    n = snprintf(destination, capacity, "%s/bin/ffmpeg", parent);
    if (n <= 0 || (size_t)n >= capacity || access(destination, X_OK) != 0) {
        destination[0] = '\0';
        return 0;
    }
    return 1;
}

static int vs_load_with_ffmpeg(sample_t *s,const char *path){
    char executable[4096];
    if (!vs_ffmpeg_executable(executable, sizeof executable)) return -1;
    const size_t maxframes=(size_t)SR*MAX_SECONDS;
    const size_t maxbytes=maxframes*2*sizeof(float);
    float *audio=(float *)malloc(maxbytes);
    if(!audio)return 0;
    int pipefd[2]={-1,-1};
    if(pipe(pipefd)!=0){free(audio);return 0;}
    posix_spawn_file_actions_t acts;
    if(posix_spawn_file_actions_init(&acts)!=0){close(pipefd[0]);close(pipefd[1]);free(audio);return 0;}
    int setup=0;
    setup|=posix_spawn_file_actions_adddup2(&acts,pipefd[1],STDOUT_FILENO);
    setup|=posix_spawn_file_actions_addclose(&acts,pipefd[0]);
    setup|=posix_spawn_file_actions_addclose(&acts,pipefd[1]);
    setup|=posix_spawn_file_actions_addopen(&acts,STDERR_FILENO,"/dev/null",O_WRONLY,0);
    setup|=posix_spawn_file_actions_addopen(&acts,STDIN_FILENO,"/dev/null",O_RDONLY,0);
    if(setup){posix_spawn_file_actions_destroy(&acts);close(pipefd[0]);close(pipefd[1]);free(audio);return 0;}
    char *const argv[]={
        executable,(char *)"-hide_banner",(char *)"-nostdin",
        (char *)"-loglevel",(char *)"error",(char *)"-filter_threads",(char *)"1",
        (char *)"-threads",(char *)"1",
        (char *)"-i",(char *)path,
        (char *)"-map",(char *)"0:a:0",(char *)"-vn",(char *)"-sn",(char *)"-dn",
        (char *)"-t",(char *)"45",(char *)"-ar",(char *)"44100",(char *)"-ac",(char *)"2",
        (char *)"-f",(char *)"f32le",(char *)"-acodec",(char *)"pcm_f32le",
        (char *)"pipe:1",NULL
    };
    pid_t child=-1;
    int spawned=posix_spawn(&child,executable,&acts,NULL,argv,environ);
    posix_spawn_file_actions_destroy(&acts);
    close(pipefd[1]);
    if(spawned!=0){close(pipefd[0]);free(audio);return 0;}

    unsigned char *dest=(unsigned char*)audio;
    size_t nbytes=0;
    int bad=0,timedout=0;
    /* 30s of inactivity timeout; data load on a worker doesn't block audio. */
    int polls=0;
    while(nbytes<maxbytes){
        struct pollfd pfd={.fd=pipefd[0],.events=POLLIN,.revents=0};
        int pr=poll(&pfd,1,250);
        if(pr<0){if(errno==EINTR)continue;bad=1;break;}
        if(pr==0){if(++polls>=120){timedout=1;break;}continue;}
        ssize_t got=read(pipefd[0],dest+nbytes,maxbytes-nbytes);
        if(got>0){nbytes+=(size_t)got;polls=0;continue;}
        if(got==0)break;
        if(errno!=EINTR){bad=1;break;}
    }
    int capped=(nbytes==maxbytes);
    if(capped||bad||timedout)kill(child,SIGTERM);
    close(pipefd[0]);
    int status=0;
    for(;;){
        if(waitpid(child,&status,0)>=0)break;
        if(errno!=EINTR){bad=1;break;}
    }
    /* Full 45s is valid even if FFmpeg was stopped after the output buffer fills. */
    size_t frames=nbytes/(2*sizeof(float));
    if(bad||timedout||frames<4||(!capped&&(!WIFEXITED(status)||WEXITSTATUS(status)!=0))){free(audio);return 0;}
    s->data=audio;
    s->frames=(uint32_t)frames;
    return 1;
}
#endif
#endif
