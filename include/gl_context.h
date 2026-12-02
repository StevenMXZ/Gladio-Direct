#ifndef GLADIO_GL_CONTEXT_H
#define GLADIO_GL_CONTEXT_H
#include "gl_renderer.h"
/* Translation-core state locking; no JNI, sockets, or command rings. */
/* Desktop capabilities implemented by the direct frontend. */
extern const char* getGLExtensions(int* count);
extern const char* gd_extension_at(unsigned index);
extern pthread_mutex_t glx_context_mutex;
#define GLX_CONTEXT_LOCK() pthread_mutex_lock(&glx_context_mutex)
#define GLX_CONTEXT_UNLOCK() pthread_mutex_unlock(&glx_context_mutex)
#endif
