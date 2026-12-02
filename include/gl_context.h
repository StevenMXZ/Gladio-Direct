#ifndef GLADIO_GL_CONTEXT_H
#define GLADIO_GL_CONTEXT_H
#include "gl_renderer.h"
/* Translation-core state locking; no JNI, sockets, or command rings. */
/* No desktop extensions advertised before the frontend validates capabilities. */
extern const char* getGLExtensions(int* count);
extern pthread_mutex_t glx_context_mutex;
#define GLX_CONTEXT_LOCK() pthread_mutex_lock(&glx_context_mutex)
#define GLX_CONTEXT_UNLOCK() pthread_mutex_unlock(&glx_context_mutex)
#endif
