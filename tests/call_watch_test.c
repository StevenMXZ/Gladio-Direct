#include "call_watch.h"
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
static void* parallel(void* unused) {
    (void)unused;
    GD_CALL_WATCH("parallel", true);
    usleep(3300000);
    return NULL;
}
static void nested(void) {
    GD_CALL_WATCH("outer", true);
    {
        GD_CALL_WATCH("inner", true);
        usleep(3300000);
    }
    usleep(1400000);
}
int main(void) {
    FILE* capture=tmpfile();assert(capture);
    int saved=dup(STDERR_FILENO);assert(saved>=0);
    assert(dup2(fileno(capture),STDERR_FILENO)>=0);
    {
        GD_CALL_WATCH("disabled", false);
        pthread_t thread;assert(!pthread_create(&thread,NULL,parallel,NULL));
        nested();
        assert(!pthread_join(thread,NULL));
    }
    gd_call_watch_stop();
    /* Restart and early scope return must not leave an active stale operation. */
    { GD_CALL_WATCH("completed", true); }
    usleep(2200000);
    gd_call_watch_stop();
    fflush(stderr);assert(dup2(saved,STDERR_FILENO)>=0);close(saved);
    rewind(capture);char log[8192]={0};assert(fread(log,1,sizeof(log)-1,capture)>0);
    assert(strstr(log,"operation=inner "));
    assert(strstr(log,"operation=outer "));
    assert(strstr(log,"operation=parallel "));
    assert(!strstr(log,"operation=disabled ") && !strstr(log,"operation=completed "));
    fclose(capture);
    return 0;
}
