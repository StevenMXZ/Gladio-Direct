#include "gl_context.h"
#include "direct.h"
#include <dlfcn.h>
#include <stdarg.h>

typedef struct GDShare { unsigned refs; } GDShare;
struct GDContext {
    EGLContext egl;
    EGLSurface surface;
    GLRenderer renderer;
    GDShare* share;
    bool initialized, owned, deleted;
    pthread_t owner;
    struct GDContext* next;
};
#define EGL_API_LIST(X) \
 X(Terminate, PFNEGLTERMINATEPROC) X(GetDisplay, PFNEGLGETDISPLAYPROC) X(Initialize, PFNEGLINITIALIZEPROC) \
 X(ChooseConfig, PFNEGLCHOOSECONFIGPROC) X(BindAPI, PFNEGLBINDAPIPROC) \
 X(CreateContext, PFNEGLCREATECONTEXTPROC) X(DestroyContext, PFNEGLDESTROYCONTEXTPROC) \
 X(CreatePbufferSurface, PFNEGLCREATEPBUFFERSURFACEPROC) \
 X(DestroySurface, PFNEGLDESTROYSURFACEPROC) X(MakeCurrent, PFNEGLMAKECURRENTPROC) \
 X(GetError, PFNEGLGETERRORPROC) X(GetProcAddress, PFNEGLGETPROCADDRESSPROC)
#define DECLARE(name, type) static type host_##name;
EGL_API_LIST(DECLARE)
static void* egl_library;
static void* gles_library;
static EGLDisplay display;
static EGLConfig config;
static GDContext* contexts;
static pthread_mutex_t runtime_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_key_t current_key;
static pthread_once_t key_once = PTHREAD_ONCE_INIT;
static _Thread_local char error_text[256];
static void error(const char* fmt, ...) {
    va_list args; va_start(args, fmt);
    vsnprintf(error_text, sizeof(error_text), fmt, args); va_end(args);
}
const char* gd_runtime_error(void) { return error_text; }
static GDContext* lookup(GDContext* ctx) {
    for (GDContext* p = contexts; p; p = p->next) if (p == ctx) return p;
    return NULL;
}
static GDProc resolve_gles(const char* name, void* unused) {
    (void)unused;
    GDProc p = gles_library ? (GDProc)dlsym(gles_library, name) : NULL;
    return p ? p : (GDProc)host_GetProcAddress(name);
}
static int initialize(void) {
    if (display) return 1;
#ifdef __ANDROID__
    const char* egl_default = "/system/lib64/libEGL.so";
    const char* gles_default = "/system/lib64/libGLESv2.so";
#else
    const char* egl_default = "libEGL.so.1";
    const char* gles_default = "libGLESv2.so.2";
#endif
    const char* path = getenv("GLADIO_EGL_LIBRARY");
    if (!egl_library) egl_library = dlopen(path ? path : egl_default, RTLD_NOW | RTLD_LOCAL);
    if (!egl_library) { error("Cannot load EGL: %s", dlerror()); return 0; }
#define LOAD(name, type) host_##name = (type)dlsym(egl_library, "egl" #name); \
    if (!host_##name) { error("Missing egl%s", #name); goto fail; }
    EGL_API_LIST(LOAD)
    EGLDisplay candidate = host_GetDisplay(EGL_DEFAULT_DISPLAY);
    EGLint major, minor;
    if (!candidate || !host_Initialize(candidate, &major, &minor)) {
        error("EGL initialization failed: 0x%x", host_GetError()); goto fail;
    }
    const EGLint attrs[] = {EGL_SURFACE_TYPE, EGL_PBUFFER_BIT,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT, EGL_RED_SIZE, 8,
        EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
        EGL_DEPTH_SIZE, 24, EGL_STENCIL_SIZE, 8, EGL_NONE};
    EGLint count;
    if (!host_ChooseConfig(candidate, attrs, &config, 1, &count) || count != 1) {
        error("No RGBA8/depth24/stencil8 GLES pbuffer config"); goto fail;
    }
    path = getenv("GLADIO_GLES_LIBRARY");
    if (!gles_library) gles_library = dlopen(path ? path : gles_default, RTLD_NOW | RTLD_LOCAL);
    /* eglGetProcAddress is sufficient on GLVND hosts without libGLESv2. */
    const char* missing;
    if (!gd_load_gles(resolve_gles, NULL, &missing)) {
        error("Missing GLES entry point: %s", missing ? missing : "unknown");
        if (gles_library) dlclose(gles_library);
        gles_library = NULL; goto fail;
    }
    display = candidate;
    return 1;
fail:
    dlclose(egl_library); egl_library = NULL;
    return 0;
}
static void thread_exit(void* value);
static void make_key(void) { pthread_key_create(&current_key, thread_exit); }

GDContext* gd_context_create(int width, int height, GDContext* shared) {
    error_text[0] = 0;
    if (width <= 0 || height <= 0 || width > 32767 || height > 32767) { error("Invalid pbuffer size"); return NULL; }
    pthread_once(&key_once, make_key);
    pthread_mutex_lock(&runtime_mutex);
    GDContext* ctx = NULL;
    if (shared && (!lookup(shared) || shared->deleted)) {
        error("Invalid shared context"); goto out;
    }
    if (!initialize() || !host_BindAPI(EGL_OPENGL_ES_API)) goto out;
    ctx = calloc(1, sizeof(*ctx));
    if (!ctx) goto out;
    /* The upstream translator generates GLSL ES 3.20, so require ES 3.2. */
    const EGLint attrs[] = {EGL_CONTEXT_MAJOR_VERSION, 3,
        EGL_CONTEXT_MINOR_VERSION, 2, EGL_NONE};
    const EGLint size[] = {EGL_WIDTH, width, EGL_HEIGHT, height, EGL_NONE};
    ctx->egl = host_CreateContext(display, config, shared ? shared->egl : EGL_NO_CONTEXT, attrs);
    if (!ctx->egl) { error("Cannot create GLES 3.2 context: 0x%x", host_GetError()); free(ctx); ctx = NULL; goto out; }
    ctx->surface = host_CreatePbufferSurface(display, config, size);
    ctx->share = shared ? shared->share : calloc(1, sizeof(GDShare));
    if (!ctx->surface || !ctx->share) {
        error("Cannot allocate context surface/state");
        if (ctx->surface) host_DestroySurface(display, ctx->surface);
        host_DestroyContext(display, ctx->egl); if (!shared) free(ctx->share);
        free(ctx); ctx = NULL; goto out;
    }
    ++ctx->share->refs;
    ctx->renderer.displaySize[0] = width; ctx->renderer.displaySize[1] = height;
    static int next_id;
    ctx->renderer.contextId = ++next_id;
    GLClientState_init(&ctx->renderer.clientState, shared ? &shared->renderer.clientState : NULL);
    GLVertexArrayObject_setBound(&ctx->renderer.clientState, 0);
    ctx->next = contexts; contexts = ctx;
out:
    pthread_mutex_unlock(&runtime_mutex);
    return ctx;
}

/* Called with runtime_mutex held and ctx's EGL context current. */
static void dispose(GDContext* ctx) {
    if (ctx->initialized) GLRenderer_destroy(&ctx->renderer);
    /* Shared object maps belong to the group, not the original context. */
    ctx->renderer.clientState.usingSharedState = --ctx->share->refs != 0;
    GLClientState_destroy(&ctx->renderer.clientState);
    if (!ctx->share->refs) free(ctx->share);
    GDContext** slot = &contexts;
    while (*slot != ctx) slot = &(*slot)->next;
    *slot = ctx->next;
    host_MakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    host_DestroySurface(display, ctx->surface);
    host_DestroyContext(display, ctx->egl);
    free(ctx);
}
int gd_context_make_current(GDContext* ctx) {
    error_text[0] = 0;
    pthread_once(&key_once, make_key);
    pthread_mutex_lock(&runtime_mutex);
    GDContext* old = pthread_getspecific(current_key);
    if (ctx && (!lookup(ctx) || ctx->deleted ||
            (ctx->owned && !pthread_equal(ctx->owner, pthread_self())))) {
        error("Context is invalid, deleted, or current on another thread");
        pthread_mutex_unlock(&runtime_mutex); return 0;
    }
    if (!display) { pthread_mutex_unlock(&runtime_mutex); return ctx == NULL; }
    if (!host_BindAPI(EGL_OPENGL_ES_API)) goto fail;
    if (old && old != ctx && old->initialized) {
        GLRenderer_drawImmediate(&old->renderer);
        glFlush();
    }
    /* Delete a released context only after a successful EGL transition. */
    if (!host_MakeCurrent(display, ctx ? ctx->surface : EGL_NO_SURFACE,
            ctx ? ctx->surface : EGL_NO_SURFACE, ctx ? ctx->egl : EGL_NO_CONTEXT)) goto fail;
    if (old && old != ctx) {
        old->owned = false;
        if (old->deleted) {
            if (host_MakeCurrent(display, old->surface, old->surface, old->egl)) {
                pthread_setspecific(current_key, NULL);
                currentRenderer = &old->renderer;
                dispose(old);
                currentRenderer = NULL;
                if (ctx && !host_MakeCurrent(display, ctx->surface, ctx->surface, ctx->egl)) goto fail;
            }
        }
    }
    pthread_setspecific(current_key, ctx);
    currentRenderer = ctx ? &ctx->renderer : NULL;
    if (ctx) {
        ctx->owned = true; ctx->owner = pthread_self();
        if (!ctx->initialized) { GLRenderer_initOnEGLContext(&ctx->renderer); ctx->initialized = true; }
    }
    pthread_mutex_unlock(&runtime_mutex); return 1;
fail:
    error("eglMakeCurrent failed: 0x%x", host_GetError());
    pthread_mutex_unlock(&runtime_mutex); return 0;
}
int gd_context_release(void) { return gd_context_make_current(NULL); }
void gd_context_destroy(GDContext* ctx) {
    pthread_once(&key_once, make_key);
    pthread_mutex_lock(&runtime_mutex);
    if (!lookup(ctx)) { pthread_mutex_unlock(&runtime_mutex); return; }
    ctx->deleted = true;
    if (!ctx->owned && host_BindAPI(EGL_OPENGL_ES_API) &&
            host_MakeCurrent(display, ctx->surface, ctx->surface, ctx->egl)) {
        GDContext* old = pthread_getspecific(current_key);
        currentRenderer = &ctx->renderer;
        dispose(ctx);
        currentRenderer = old ? &old->renderer : NULL;
        if (old && !host_MakeCurrent(display, old->surface, old->surface, old->egl)) {
            old->owned = false;
            currentRenderer = NULL;
            pthread_setspecific(current_key, NULL);
            error("Could not restore previous EGL context: 0x%x", host_GetError());
        }
    }
    pthread_mutex_unlock(&runtime_mutex);
}
static void thread_exit(void* value) {
    /* POSIX clears the key before invoking this callback. */
    pthread_setspecific(current_key, value);
    gd_context_release();
}

int gd_runtime_shutdown(void) {
    pthread_mutex_lock(&runtime_mutex);
    if (contexts) { error("Contexts still exist"); pthread_mutex_unlock(&runtime_mutex); return 0; }
    int ok = !display || host_Terminate(display);
    if (ok) display = EGL_NO_DISPLAY;
    pthread_mutex_unlock(&runtime_mutex);
    return ok;
}
