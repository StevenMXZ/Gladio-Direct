#ifndef GD_DIRECT_API_H
#define GD_DIRECT_API_H
#include "gl_context.h"
#include "call_watch.h"
#define GD_STARTUP_WATCH() GD_CALL_WATCH(__func__, currentRenderer && currentRenderer->profile.enabled && !currentRenderer->startupPresented)
#include "direct.h"
#include "target.h"
#define API(ret,name,args) GD_PUBLIC ret api_##name args __asm__(#name); GD_PUBLIC ret api_##name args
int gd_api_ready(void);
int gd_api_state_change(void);
void gd_api_error_at(GLenum error, const char* operation);
#define gd_api_error(error) gd_api_error_at(error, __func__)
#endif
