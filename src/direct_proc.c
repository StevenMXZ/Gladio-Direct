#include "direct.h"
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
    return self ? (GLProc)dlsym(self,(const char*)name) : NULL;
}
GLProc glXGetProcAddress(const unsigned char* name) { return glXGetProcAddressARB(name); }
