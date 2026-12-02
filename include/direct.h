#ifndef GD_DIRECT_H
#define GD_DIRECT_H
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
#define GD_PUBLIC __attribute__((visibility("default")))
typedef struct GDContext GDContext;
/* Development/offscreen runtime API; normal applications use GLX. */
GD_PUBLIC GDContext* gd_context_create(int width, int height, GDContext* share);
GD_PUBLIC int gd_context_make_current(GDContext* context);
GD_PUBLIC int gd_context_release(void);
/* A current context is deleted after its owning thread releases it. */
GD_PUBLIC void gd_context_destroy(GDContext* context);
GD_PUBLIC const char* gd_runtime_error(void);
/* Shut down EGL only after all contexts have been destroyed. */
GD_PUBLIC int gd_runtime_shutdown(void);
#ifdef __cplusplus
}
#endif
#endif
