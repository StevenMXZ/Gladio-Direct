#include "gl_context.h"
pthread_mutex_t glx_context_mutex = PTHREAD_MUTEX_INITIALIZER;
const char* getGLExtensions(int* count) {
    if (count) *count = 0;
    return "";
}
