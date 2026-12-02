#include "direct_api.h"
#include <dlfcn.h>
#include <pthread.h>
#include <string.h>
typedef void (*GLProc)(void);
GD_PUBLIC GLProc glXGetProcAddressARB(const unsigned char* name);
GD_PUBLIC GLProc glXGetProcAddress(const unsigned char* name);
static pthread_once_t once = PTHREAD_ONCE_INIT;
static void* self;
static void find_self(void) {
    Dl_info info;
    if (dladdr((void*)find_self, &info) && info.dli_fname)
        self = dlopen(info.dli_fname, RTLD_NOW | RTLD_NOLOAD);
}
GLProc glXGetProcAddressARB(const unsigned char* name) {
    if (!name || strncmp((const char*)name,"gl",2)) return NULL;
    pthread_once(&once,find_self);
    /* Never return untranslated driver entry points for unsupported desktop GL. */
    GLProc result=self ? (GLProc)dlsym(self,(const char*)name) : NULL;
    const char* profile=getenv("GLADIO_PROFILE");
    if(!result&&profile&&!strcmp(profile,"1")){
        static pthread_mutex_t diagnosticLock=PTHREAD_MUTEX_INITIALIZER;
        static char missing[64][128];static unsigned count;
        pthread_mutex_lock(&diagnosticLock);
        unsigned i;for(i=0;i<count;i++)if(!strcmp(missing[i],(const char*)name))break;
        if(i==count&&count<64){
            snprintf(missing[count++],128,"%s",name);
            println("GladioMissingProc name=%s",name);
        }
        pthread_mutex_unlock(&diagnosticLock);
    }
    return result;
}
GLProc glXGetProcAddress(const unsigned char* name) { return glXGetProcAddressARB(name); }
