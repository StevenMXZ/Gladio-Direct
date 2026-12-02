#include "gl_context.h"
#include "direct.h"
#include "target.h"
#include "attrib_stack.h"
#include "thread_pool.h"
#include <dlfcn.h>
#include <stdarg.h>
#include <sys/socket.h>
#ifdef __ANDROID__
#include <android/hardware_buffer.h>
#endif

typedef struct GDShare { unsigned refs;ArrayList retiredTextures; } GDShare;
struct GDTarget {
    int width, height, refs;
    bool native, deleted, storageChosen, direct;
    EGLSurface surface;
    EGLImageKHR image, presentImage;
#ifdef __ANDROID__
    AHardwareBuffer *buffer, *presentBuffer;
#endif
    struct GDTarget* next;
};
typedef struct GDView {
    GDTarget* target;
    GLuint fbo, texture, depth, presentFbo, presentTexture;
    struct GDView* next;
} GDView;
struct GDContext {
    EGLContext egl;
    EGLSurface surface;
    GLRenderer renderer;
    GDShare* share;
    ThreadPool* decodePool;
    GDTarget *draw, *read;
    GDView* views;
    GLuint default_draw, default_read;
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
static GDTarget* targets;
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
/* Query the actual GLES implementation, never the public desktop GL wrapper. */
const char* gd_host_renderer(void) {
    if (!gd_context_current()) return NULL;
    PFNGLGETSTRINGPROC get_string = (PFNGLGETSTRINGPROC)resolve_gles("glGetString", NULL);
    return get_string ? (const char*)get_string(GL_RENDERER) : NULL;
}
bool gd_host_has_extension(const char* name) {
    PFNGLGETSTRINGIPROC get = (PFNGLGETSTRINGIPROC)resolve_gles("glGetStringi", NULL);
    if (!get) return false;
    GLint n = 0; glGetIntegerv(GL_NUM_EXTENSIONS, &n);
    for (GLint i=0;i<n;i++) {
        const char* ext=(const char*)get(GL_EXTENSIONS,i);
        if(ext&&!strcmp(ext,name))return true;
    }
    return false;
}
/* Query native compressed formats once per GLES context; Vulkan support is
 * not evidence that the corresponding GLES driver supports the format. */
static uint8_t host_s3tc_mask(void){
    const char* force=getenv("GLADIO_EMULATE_BCN");
    if(force&&!strcmp(force,"1"))return 0;
    GLint count=0;glGetIntegerv(GL_NUM_COMPRESSED_TEXTURE_FORMATS,&count);
    if(count<=0||count>4096)return 0;
    GLint* formats=malloc((size_t)count*sizeof(*formats));if(!formats)return 0;
    glGetIntegerv(GL_COMPRESSED_TEXTURE_FORMATS,formats);
    uint8_t mask=0;
    for(int i=0;i<count;i++)if(formats[i]>=0x83f0&&formats[i]<=0x83f3)mask|=1u<<(formats[i]-0x83f0);
    free(formats);return mask;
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
static PFNEGLCREATEIMAGEKHRPROC create_image;
static PFNEGLDESTROYIMAGEKHRPROC destroy_image;
static void thread_exit(void* value);
static void make_key(void) { pthread_key_create(&current_key, thread_exit); }
static bool target_valid(GDTarget* t) {
    for (GDTarget* p = targets; p; p = p->next) if (p == t) return !p->deleted;
    return false;
}
static void target_unref(GDTarget* t) {
    if (!t || --t->refs) return;
    GDTarget** p = &targets;
    while (*p != t) p = &(*p)->next;
    *p = t->next;
    if (t->surface) host_DestroySurface(display,t->surface);
    if (t->image && t->image!=t->presentImage) destroy_image(display,t->image);
    if (t->presentImage) destroy_image(display,t->presentImage);
#ifdef __ANDROID__
    if (t->buffer) AHardwareBuffer_release(t->buffer);
    if (t->presentBuffer) AHardwareBuffer_release(t->presentBuffer);
#endif
    free(t);
}
GDTarget* gd_target_create(int width, int height, int native) {
    if (width <= 0 || height <= 0 || width > 32767 || height > 32767) return NULL;
    pthread_mutex_lock(&runtime_mutex);
    GDTarget* t = NULL;
    if (!initialize()) goto out;
    t = calloc(1,sizeof(*t));
    if (!t) goto out;
    t->width=width; t->height=height; t->native=native; t->refs=1;
#ifdef __ANDROID__
    if (native) {
        PFNEGLGETNATIVECLIENTBUFFERANDROIDPROC client_buffer =
            (PFNEGLGETNATIVECLIENTBUFFERANDROIDPROC)host_GetProcAddress("eglGetNativeClientBufferANDROID");
        create_image = (PFNEGLCREATEIMAGEKHRPROC)host_GetProcAddress("eglCreateImageKHR");
        destroy_image = (PFNEGLDESTROYIMAGEKHRPROC)host_GetProcAddress("eglDestroyImageKHR");
        if (!client_buffer || !create_image || !destroy_image) goto fail;
        AHardwareBuffer_Desc desc = {.width=width,.height=height,.layers=1,
            .format=native==24?AHARDWAREBUFFER_FORMAT_R8G8B8X8_UNORM:AHARDWAREBUFFER_FORMAT_R8G8B8A8_UNORM,
            .usage=AHARDWAREBUFFER_USAGE_GPU_COLOR_OUTPUT|AHARDWAREBUFFER_USAGE_GPU_SAMPLED_IMAGE|
                   AHARDWAREBUFFER_USAGE_CPU_READ_OFTEN|AHARDWAREBUFFER_USAGE_CPU_WRITE_OFTEN};
        desc.usage|=AHARDWAREBUFFER_USAGE_COMPOSER_OVERLAY;
        if(AHardwareBuffer_allocate(&desc,&t->presentBuffer)){
            desc.usage&=~AHARDWAREBUFFER_USAGE_COMPOSER_OVERLAY;
            if(AHardwareBuffer_allocate(&desc,&t->presentBuffer))goto fail;
        }
        EGLint attrs[] = {EGL_IMAGE_PRESERVED_KHR,EGL_TRUE,EGL_NONE};
        t->presentImage=create_image(display,EGL_NO_CONTEXT,EGL_NATIVE_BUFFER_ANDROID,client_buffer(t->presentBuffer),attrs);
        t->image=t->presentImage;
        if (!t->presentImage) goto fail;
    } else
#else
#ifndef GLADIO_HOST_X11_TEST
    if (native) goto fail;
#endif
#endif
    {
        EGLint size[] = {EGL_WIDTH,width,EGL_HEIGHT,height,EGL_NONE};
        t->surface=host_CreatePbufferSurface(display,config,size);
        if (!t->surface) goto fail;
    }
    t->next=targets; targets=t; goto out;
fail:
    error("Cannot allocate %dx%d %s target: EGL 0x%x",width,height,native?"AHB":"pbuffer",host_GetError());
    if (t->image && t->image!=t->presentImage) destroy_image(display,t->image);
    if (t->presentImage) destroy_image(display,t->presentImage);
#ifdef __ANDROID__
    if (t->buffer) AHardwareBuffer_release(t->buffer);
    if (t->presentBuffer) AHardwareBuffer_release(t->presentBuffer);
#endif
    free(t); t=NULL;
out:
    pthread_mutex_unlock(&runtime_mutex); return t;
}
void gd_target_destroy(GDTarget* t) {
    pthread_mutex_lock(&runtime_mutex);
    if (target_valid(t)) { t->deleted=true; target_unref(t); }
    pthread_mutex_unlock(&runtime_mutex);
}
int gd_target_send(GDTarget* t, int fd) {
    int result=-1;
    pthread_mutex_lock(&runtime_mutex);
    if (!target_valid(t) || !t->native) goto out;
#ifdef __ANDROID__
    result=AHardwareBuffer_sendHandleToUnixSocket(t->presentBuffer,fd);
#elif defined(GLADIO_HOST_X11_TEST)
    /* Protocol-only host test: matches Ludashi's existing host AHB stub. */
    struct {uint32_t width,height,layers,format;uint64_t usage;uint32_t stride,rfu0;uint64_t rfu1;} desc={
        .width=t->width,.height=t->height,.layers=1,.format=1,.stride=t->width};
    result=send(fd,&desc,sizeof(desc),MSG_NOSIGNAL)==sizeof(desc)?0:-1;
#endif
out:
    pthread_mutex_unlock(&runtime_mutex); return result;
}
#if defined(GLADIO_HOST_X11_TEST) && !defined(__ANDROID__)
/* Exercise the same EGLImage/FBO and presentation code on Mesa. Only the
   Unix-socket AHB transport is simulated by the existing server host fixture. */
static int host_images(GDContext* c,GDTarget* t){
    create_image=(PFNEGLCREATEIMAGEKHRPROC)host_GetProcAddress("eglCreateImageKHR");
    destroy_image=(PFNEGLDESTROYIMAGEKHRPROC)host_GetProcAddress("eglDestroyImageKHR");
    if(!create_image||!destroy_image)return 0;
    GLint previous;glGetIntegerv(GL_TEXTURE_BINDING_2D,&previous);
    GLuint textures[2];glGenTextures(2,textures);EGLint attrs[]={EGL_IMAGE_PRESERVED_KHR,EGL_TRUE,EGL_NONE};
    for(int i=0;i<2;i++){
        glBindTexture(GL_TEXTURE_2D,textures[i]);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,t->width,t->height,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
        EGLImageKHR image=create_image(display,c->egl,EGL_GL_TEXTURE_2D_KHR,(EGLClientBuffer)(uintptr_t)textures[i],attrs);
        if(i)t->presentImage=image;else t->image=image;
    }
    glBindTexture(GL_TEXTURE_2D,previous);glDeleteTextures(2,textures);
    return t->image&&t->presentImage;
}
#endif
#ifdef __ANDROID__
typedef void (*GDFlipFramebuffer)(GLenum,GLenum,GLint);
static GDFlipFramebuffer flip_framebuffer(void){
    const char* disabled=getenv("GLADIO_DIRECT_RGBA");
    if(disabled&&!strcmp(disabled,"0"))return NULL;
    if(!gd_host_has_extension("GL_MESA_framebuffer_flip_y"))return NULL;
    return (GDFlipFramebuffer)resolve_gles("glFramebufferParameteriMESA",NULL);
}
static bool choose_storage(GDTarget* t,bool allow_direct){
    if(t->storageChosen)return true;
    if(allow_direct&&flip_framebuffer()){
        t->direct=true;t->storageChosen=true;return true;
    }
    AHardwareBuffer_Desc desc;AHardwareBuffer_describe(t->presentBuffer,&desc);
    /* The private render image is only used by GLES. CPU access and overlay
       flags are required by neither the GPU blit nor desktop glReadPixels. */
    desc.stride=0;desc.usage=AHARDWAREBUFFER_USAGE_GPU_COLOR_OUTPUT|AHARDWAREBUFFER_USAGE_GPU_SAMPLED_IMAGE;
    PFNEGLGETNATIVECLIENTBUFFERANDROIDPROC client_buffer=
        (PFNEGLGETNATIVECLIENTBUFFERANDROIDPROC)host_GetProcAddress("eglGetNativeClientBufferANDROID");
    if(!client_buffer||AHardwareBuffer_allocate(&desc,&t->buffer))return false;
    EGLint attrs[]={EGL_IMAGE_PRESERVED_KHR,EGL_TRUE,EGL_NONE};
    EGLImageKHR image=create_image(display,EGL_NO_CONTEXT,EGL_NATIVE_BUFFER_ANDROID,client_buffer(t->buffer),attrs);
    if(!image){AHardwareBuffer_release(t->buffer);t->buffer=NULL;return false;}
    t->image=image;t->storageChosen=true;return true;
}
#endif
static GDView* view(GDContext* c, GDTarget* t) {
#if defined(GLADIO_HOST_X11_TEST) && !defined(__ANDROID__)
    if(t&&t->native&&!t->image&&!host_images(c,t))return NULL;
#endif
    if (!t || !t->image) return NULL;
#ifdef __ANDROID__
    if(!choose_storage(t,true))return NULL;
#endif
    for (GDView* v=c->views;v;v=v->next) if (v->target==t) return v;
    PFNGLEGLIMAGETARGETTEXTURE2DOESPROC image_texture=
        (PFNGLEGLIMAGETARGETTEXTURE2DOESPROC)host_GetProcAddress("glEGLImageTargetTexture2DOES");
    if (!image_texture) return NULL;
    GDView* v=calloc(1,sizeof(*v)); if(!v) return NULL;
    GLint tex,rb,draw,read;
    glGetIntegerv(GL_TEXTURE_BINDING_2D,&tex); glGetIntegerv(GL_RENDERBUFFER_BINDING,&rb);
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&draw); glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);
    glGenTextures(1,&v->texture); glBindTexture(GL_TEXTURE_2D,v->texture);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    image_texture(GL_TEXTURE_2D,t->image);
    glGenRenderbuffers(1,&v->depth); glBindRenderbuffer(GL_RENDERBUFFER,v->depth);
    glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH24_STENCIL8,t->width,t->height);
    glGenFramebuffers(1,&v->fbo); glBindFramebuffer(GL_FRAMEBUFFER,v->fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,v->texture,0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_STENCIL_ATTACHMENT,GL_RENDERBUFFER,v->depth);
    bool complete=glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
#ifdef __ANDROID__
    if(t->direct){
        GDFlipFramebuffer flip=flip_framebuffer();
        typedef void (*GDGetFlip)(GLenum,GLenum,GLint*);
        GDGetFlip get_flip=(GDGetFlip)resolve_gles("glGetFramebufferParameterivMESA",NULL);
        GLint flipped=0;
        if(flip&&get_flip){flip(GL_FRAMEBUFFER,0x8BBB,1);get_flip(GL_FRAMEBUFFER,0x8BBB,&flipped);}
        complete=complete&&flipped==1;
    }
#endif
    if(!t->direct){
    glGenTextures(1,&v->presentTexture);glBindTexture(GL_TEXTURE_2D,v->presentTexture);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    image_texture(GL_TEXTURE_2D,t->presentImage);
    glGenFramebuffers(1,&v->presentFbo);glBindFramebuffer(GL_FRAMEBUFFER,v->presentFbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,v->presentTexture,0);
    complete=complete&&glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
    }
    glBindTexture(GL_TEXTURE_2D,tex); glBindRenderbuffer(GL_RENDERBUFFER,rb);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,draw); glBindFramebuffer(GL_READ_FRAMEBUFFER,read);
    if (!complete) {
        glDeleteFramebuffers(1,&v->fbo); glDeleteTextures(1,&v->texture);glDeleteRenderbuffers(1,&v->depth);
        glDeleteFramebuffers(1,&v->presentFbo);glDeleteTextures(1,&v->presentTexture);
        free(v);
#ifdef __ANDROID__
        if(t->direct){t->direct=false;t->storageChosen=false;if(choose_storage(t,false))return view(c,t);}
#endif
        return NULL;
    }
    v->target=t; ++t->refs;v->next=c->views;c->views=v;return v;
}
static void sweep_views(GDContext* c, bool all) {
    GDView** slot=&c->views;
    while (*slot) {
        GDView* v=*slot;
        if (all || (v->target->deleted && v->target!=c->draw && v->target!=c->read)) {
            *slot=v->next;glDeleteFramebuffers(1,&v->fbo);glDeleteTextures(1,&v->texture);
            glDeleteFramebuffers(1,&v->presentFbo);glDeleteTextures(1,&v->presentTexture);
            glDeleteRenderbuffers(1,&v->depth);target_unref(v->target);free(v);
        } else slot=&v->next;
    }
}
static EGLSurface surface(GDContext* c,GDTarget* t) { return t && t->surface?t->surface:c->surface; }
GDContext* gd_context_create(int width,int height,GDContext* shared) {
    error_text[0]=0;
    if(width<=0||height<=0||width>32767||height>32767)return NULL;
    pthread_once(&key_once,make_key);pthread_mutex_lock(&runtime_mutex);
    GDContext* c=NULL;
    if(shared&&(!lookup(shared)||shared->deleted))goto out;
    if(!initialize()||!host_BindAPI(EGL_OPENGL_ES_API))goto out;
    c=calloc(1,sizeof(*c));if(!c)goto out;
    EGLint attrs[]={EGL_CONTEXT_MAJOR_VERSION,3,EGL_CONTEXT_MINOR_VERSION,2,EGL_NONE};
    EGLint size[]={EGL_WIDTH,width,EGL_HEIGHT,height,EGL_NONE};
    c->egl=host_CreateContext(display,config,shared?shared->egl:EGL_NO_CONTEXT,attrs);
    if(!c->egl)goto fail;
    c->surface=host_CreatePbufferSurface(display,config,size);
    c->share=shared?shared->share:calloc(1,sizeof(GDShare));
    if(!c->surface||!c->share)goto fail;
    ++c->share->refs; c->renderer.displaySize[0]=width;c->renderer.displaySize[1]=height;
    static int id;c->renderer.contextId=++id;c->renderer.apiMajor=3;c->renderer.apiMinor=3;c->renderer.apiProfile=2;
    const char* legacy=getenv("GLADIO_LEGACY_VERSION");if(legacy&&!strcmp(legacy,"1")){c->renderer.apiMajor=2;c->renderer.apiMinor=1;}
    GLClientState_init(&c->renderer.clientState,shared?&shared->renderer.clientState:NULL);
    GLVertexArrayObject_setBound(&c->renderer.clientState,0);
    c->next=contexts;contexts=c;goto out;
fail:
    error("Cannot create GLES 3.2 context/surface: EGL 0x%x",host_GetError());
    if(c->surface)host_DestroySurface(display,c->surface);
    if(c->egl)host_DestroyContext(display,c->egl);
    if(!shared)free(c->share);free(c);c=NULL;
out:
    pthread_mutex_unlock(&runtime_mutex);return c;
}
static void collect_shared_locked(GDContext* c);
static void dispose(GDContext* c) {
    ThreadPool_destroy(c->decodePool);
    if(c->initialized){ShaderConverter_useProgram(0);GLRenderer_destroy(&c->renderer);}
    sweep_views(c,true);target_unref(c->draw);target_unref(c->read);
    c->renderer.clientState.usingSharedState=--c->share->refs!=0;
    GLClientState_destroy(&c->renderer.clientState);
    if(!c->share->refs){for(int i=0;i<c->share->retiredTextures.size;i++){GLTexture* t=c->share->retiredTextures.elements[i];glDeleteTextures(1,&t->id);gd_bc_clear(t);free(t);}ArrayList_free(&c->share->retiredTextures,false);}
    GDContext** slot=&contexts;while(*slot!=c)slot=&(*slot)->next;*slot=c->next;
    if(c->share->refs)collect_shared_locked(c);else free(c->share);
    host_MakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);
    host_DestroySurface(display,c->surface);host_DestroyContext(display,c->egl);free(c);
}
unsigned gd_context_id(GDContext* c){pthread_mutex_lock(&runtime_mutex);unsigned id=lookup(c)?c->renderer.contextId:0;pthread_mutex_unlock(&runtime_mutex);return id;}
GDContext* gd_context_current(void) { pthread_once(&key_once,make_key);return pthread_getspecific(current_key); }
struct ThreadPool* gd_decode_pool(void){
    GDContext* c=gd_context_current();
    if(!c)return NULL;
    if(!c->decodePool){
        long cpus=sysconf(_SC_NPROCESSORS_ONLN);
        if(cpus>1)c->decodePool=ThreadPool_init(cpus>4?4:cpus);
    }
    return c->decodePool;
}
unsigned gd_default_framebuffer(unsigned target) {
    GDContext* c=gd_context_current();return !c?0:target==GL_READ_FRAMEBUFFER?c->default_read:c->default_draw;
}
int gd_context_bind(GDContext* c,GDTarget* draw,GDTarget* read) {
    pthread_once(&key_once,make_key);pthread_mutex_lock(&runtime_mutex);
    GDContext* old=pthread_getspecific(current_key);
    if(c&&(!lookup(c)||c->deleted||(c->owned&&!pthread_equal(c->owner,pthread_self()))))goto fail;
    if((draw&&!target_valid(draw))||(read&&!target_valid(read)))goto fail;
    if(!display){pthread_mutex_unlock(&runtime_mutex);return c==NULL;}
    if(old&&old!=c&&old->initialized){GLRenderer_drawImmediate(&old->renderer);glFlush();}
    bool same_surfaces=c&&old==c&&surface(c,draw)==surface(c,c->draw)&&surface(c,read)==surface(c,c->read);
    if(!same_surfaces&&(!host_BindAPI(EGL_OPENGL_ES_API)||!host_MakeCurrent(display,c?surface(c,draw):EGL_NO_SURFACE,
            c?surface(c,read):EGL_NO_SURFACE,c?c->egl:EGL_NO_CONTEXT)))goto fail;
    pthread_setspecific(current_key,NULL);currentRenderer=NULL;
    if(old&&old!=c){old->owned=false;if(old->deleted){
        if(host_MakeCurrent(display,old->surface,old->surface,old->egl)){
            currentRenderer=&old->renderer;dispose(old);currentRenderer=NULL;
            if(c&&!host_MakeCurrent(display,surface(c,draw),surface(c,read),c->egl))goto fail;
        }
    }}
    if(c){
        currentRenderer=&c->renderer;
        GDView *dv=view(c,draw),*rv=draw==read?dv:view(c,read);
        if((draw&&draw->image&&!dv)||(read&&read->image&&!rv))goto failed_current;
        GLuint df=dv?dv->fbo:0,rf=rv?rv->fbo:0;
        if(!c->initialized){GLRenderer_initOnEGLContext(&c->renderer);c->renderer.hostAnisotropy=gd_host_has_extension("GL_EXT_texture_filter_anisotropic");c->renderer.hostS3TC=host_s3tc_mask();c->initialized=true;for(int k=0;k<MAX_GENERIC_VERTEX_ATTRIBS;k++)c->renderer.genericValues[k][3]=1;
            if(draw)glViewport(0,0,draw->width,draw->height);}
        if(draw)++draw->refs;if(read)++read->refs;
        target_unref(c->draw);target_unref(c->read);c->draw=draw;c->read=read;
        GLClientState* s=&c->renderer.clientState;
        if(s->framebuffer[1]==c->default_draw){glBindFramebuffer(GL_DRAW_FRAMEBUFFER,df);s->framebuffer[1]=df;s->framebuffer[0]=df;}
        if(s->framebuffer[2]==c->default_read){glBindFramebuffer(GL_READ_FRAMEBUFFER,rf);s->framebuffer[2]=rf;}
        c->default_draw=df;c->default_read=rf;c->renderer.displayBuffer=df;
        if(draw){c->renderer.displaySize[0]=draw->width;c->renderer.displaySize[1]=draw->height;}
        sweep_views(c,false);if(!same_surfaces)collect_shared_locked(c);c->owned=true;c->owner=pthread_self();
    }
    pthread_setspecific(current_key,c);currentRenderer=c?&c->renderer:NULL;
    pthread_mutex_unlock(&runtime_mutex);return 1;
failed_current:
    c->owned=false;host_MakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);currentRenderer=NULL;
fail:
    error("Cannot bind context/drawables: EGL 0x%x",display?host_GetError():0);
    pthread_mutex_unlock(&runtime_mutex);return 0;
}
int gd_context_make_current(GDContext* c){return gd_context_bind(c,NULL,NULL);}
int gd_context_release(void){return gd_context_bind(NULL,NULL,NULL);}
void gd_context_destroy(GDContext* c){
    pthread_once(&key_once,make_key);pthread_mutex_lock(&runtime_mutex);
    if(lookup(c)){c->deleted=true;if(!c->owned&&host_BindAPI(EGL_OPENGL_ES_API)&&
        host_MakeCurrent(display,c->surface,c->surface,c->egl)){
        GDContext* old=pthread_getspecific(current_key);currentRenderer=&c->renderer;dispose(c);
        currentRenderer=old?&old->renderer:NULL;
        if(old&&!host_MakeCurrent(display,surface(old,old->draw),surface(old,old->read),old->egl)){
            old->owned=false;pthread_setspecific(current_key,NULL);currentRenderer=NULL;}
    }}pthread_mutex_unlock(&runtime_mutex);
}
static void thread_exit(void* value){pthread_setspecific(current_key,value);gd_context_release();}
int gd_runtime_shutdown(void){
    pthread_mutex_lock(&runtime_mutex);
    if(contexts||targets){error("Contexts or targets still exist");pthread_mutex_unlock(&runtime_mutex);return 0;}
    int ok=!display||host_Terminate(display);if(ok)display=EGL_NO_DISPLAY;
    pthread_mutex_unlock(&runtime_mutex);return ok;
}
static bool buffer_in_vao(GLVertexArrayObject* vao,GLBuffer* b){
    for(unsigned i=0;i<MAX_BUFFER_TARGETS;i++)if(vao->buffer[i]==b)return true;
    for(unsigned i=0;i<VERTEX_ATTRIB_COUNT;i++)if(vao->attribs[i].boundArrayBuffer==b->id)return true;
    return false;
}
static bool buffer_referenced(GDShare* share,GLBuffer* b){
    for(GDContext* c=contexts;c;c=c->next)if(c->share==share){GLClientState* s=&c->renderer.clientState;
        if(buffer_in_vao(&s->defaultVAO,b))return true;
        for(int i=0;i<s->vertexArrays.size;i++)if(buffer_in_vao(s->vertexArrays.entries[i].value,b))return true;}
    return false;
}
static bool texture_referenced(GDShare* share,GLTexture* t){
    for(GDContext* c=contexts;c;c=c->next)if(c->share==share){
        for(unsigned i=0;i<MAX_TEXTURES;i++)for(unsigned j=0;j<MAX_TEXTURE_TARGETS;j++)if(c->renderer.clientState.texture[i][j]==t)return true;
        for(int k=0;k<c->renderer.attribStacks.size;k++){AttribStack* stack=c->renderer.attribStacks.elements[k];
            for(unsigned i=0;i<MAX_TEXTURES;i++)for(unsigned j=0;j<MAX_TEXTURE_TARGETS;j++)if(stack->boundTexture[i][j]==t)return true;}
    }return false;
}
static void collect_shared_locked(GDContext* c){
    GLX_CONTEXT_LOCK();SparseArray* buffers=c->renderer.clientState.buffers;
    for(int i=buffers->size-1;i>=0;i--){GLBuffer* b=buffers->entries[i].value;
        if(b->deletePending&&!buffer_referenced(c->share,b)){glDeleteBuffers(1,&b->id);free(b->mappedData);free(b);SparseArray_removeAt(buffers,i);}}
    for(int i=c->share->retiredTextures.size-1;i>=0;i--){GLTexture* t=c->share->retiredTextures.elements[i];
        if(!texture_referenced(c->share,t)){glDeleteTextures(1,&t->id);gd_bc_clear(t);free(t);ArrayList_removeAt(&c->share->retiredTextures,i);}}
    GLX_CONTEXT_UNLOCK();
}
void gd_collect_shared(void){pthread_mutex_lock(&runtime_mutex);GDContext* c=gd_context_current();if(c)collect_shared_locked(c);pthread_mutex_unlock(&runtime_mutex);}
static void forget_buffer(GLVertexArrayObject* vao,GLBuffer* b){
    for(unsigned i=0;i<MAX_BUFFER_TARGETS;i++)if(vao->buffer[i]==b)vao->buffer[i]=NULL;
    for(unsigned i=0;i<VERTEX_ATTRIB_COUNT;i++)if(vao->attribs[i].boundArrayBuffer==b->id){vao->attribs[i].boundArrayBuffer=0;vao->attribs[i].pointer=NULL;vao->attribs[i].state=0;}
}
void gd_delete_shared_buffer(unsigned id){
    pthread_mutex_lock(&runtime_mutex);GDContext* c=gd_context_current();if(!c)goto out;
    GLX_CONTEXT_LOCK();GLClientState* s=&c->renderer.clientState;GLBuffer* b=SparseArray_get(s->buffers,id);
    if(b){
        const GLenum targets[]={GL_ARRAY_BUFFER,GL_ELEMENT_ARRAY_BUFFER,GL_PIXEL_PACK_BUFFER,GL_PIXEL_UNPACK_BUFFER,GL_UNIFORM_BUFFER,GL_TEXTURE_BUFFER,GL_COPY_READ_BUFFER,GL_COPY_WRITE_BUFFER,GL_TRANSFORM_FEEDBACK_BUFFER,GL_SHADER_STORAGE_BUFFER,GL_DRAW_INDIRECT_BUFFER,GL_DISPATCH_INDIRECT_BUFFER,GL_ATOMIC_COUNTER_BUFFER};
        for(unsigned i=0;i<MAX_BUFFER_TARGETS;i++)if(s->vao->buffer[i]==b)glBindBuffer(targets[i],0);
        forget_buffer(&s->defaultVAO,b);for(int i=0;i<s->vertexArrays.size;i++)forget_buffer(s->vertexArrays.entries[i].value,b);
        b->deletePending=true;
    }else glDeleteBuffers(1,&id);
    GLX_CONTEXT_UNLOCK();collect_shared_locked(c);
out:pthread_mutex_unlock(&runtime_mutex);
}
void gd_delete_shared_texture(unsigned id){
    pthread_mutex_lock(&runtime_mutex);GDContext* c=gd_context_current();if(!c)goto out;
    GLX_CONTEXT_LOCK();GLClientState* s=&c->renderer.clientState;GLTexture* t=SparseArray_get(s->textures,id);
    if(t){GLint active;glGetIntegerv(GL_ACTIVE_TEXTURE,&active);
        for(unsigned i=0;i<MAX_TEXTURES;i++)for(unsigned j=0;j<MAX_TEXTURE_TARGETS;j++)if(s->texture[i][j]==t){s->texture[i][j]=NULL;glActiveTexture(GL_TEXTURE0+i);glBindTexture(getTexTargetAt(j),0);}
        glActiveTexture(active);SparseArray_remove(s->textures,id);ArrayList_add(&c->share->retiredTextures,t);}
    GLX_CONTEXT_UNLOCK();collect_shared_locked(c);
out:pthread_mutex_unlock(&runtime_mutex);
}

void gd_target_acquire(GDTarget* t){pthread_mutex_lock(&runtime_mutex);if(t)++t->refs;pthread_mutex_unlock(&runtime_mutex);}
void gd_target_release(GDTarget* t){pthread_mutex_lock(&runtime_mutex);target_unref(t);pthread_mutex_unlock(&runtime_mutex);}
int gd_context_copy_target(GDTarget* source){
    pthread_mutex_lock(&runtime_mutex);GDContext* c=gd_context_current();int ok=0;
    if(!c||!source||!c->draw)goto out;
    GLint draw,read;glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&draw);glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);
    GDView* v=view(c,source);if(source->image&&!v)goto out;
    if(!source->image&&!host_MakeCurrent(display,surface(c,c->draw),surface(c,source),c->egl))goto out;
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,c->default_draw);glBindFramebuffer(GL_READ_FRAMEBUFFER,v?v->fbo:0);
    GLint scissor=glIsEnabled(GL_SCISSOR_TEST);if(scissor)glDisable(GL_SCISSOR_TEST);
    int w=MIN(source->width,c->draw->width),h=MIN(source->height,c->draw->height);
    glBlitFramebuffer(0,0,w,h,0,0,w,h,GL_COLOR_BUFFER_BIT,GL_NEAREST);
    if(scissor)glEnable(GL_SCISSOR_TEST);
    if(!source->image)host_MakeCurrent(display,surface(c,c->draw),surface(c,c->read),c->egl);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,draw);glBindFramebuffer(GL_READ_FRAMEBUFFER,read);ok=1;
out:pthread_mutex_unlock(&runtime_mutex);return ok;
}

/* X pixmaps are top-left oriented; GLES attachment storage is bottom-left.
   Keep logical back/front contents unflipped and export a separate AHB image. */
static void log_presentation(GDContext* c,bool direct){
    unsigned bit=direct?1:2;
    if(c->renderer.loggedPresentation&bit)return;
    c->renderer.loggedPresentation|=bit;
    println("Gladio: Presentation - %s (context %u, %dx%d)",direct?"Direct RGBA (no blit)":"RGBA + Y-flip blit",(unsigned)c->renderer.contextId,c->draw->width,c->draw->height);
}
int gd_context_prepare_present(void){
    pthread_mutex_lock(&runtime_mutex);GDContext* c=gd_context_current();int ok=0;
    if(!c||!c->draw)goto out;
    if(c->draw->direct){log_presentation(c,true);ok=1;goto out;}
    if(!c->draw->image){ok=1;goto out;} /* Host wire test has no AHB import. */
    GDView* v=view(c,c->draw);if(!v)goto out;
    GLint draw,read;glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&draw);glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);
    GLboolean scissor=glIsEnabled(GL_SCISSOR_TEST);if(scissor)glDisable(GL_SCISSOR_TEST);
    glBindFramebuffer(GL_READ_FRAMEBUFFER,v->fbo);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,v->presentFbo);
    int w=c->draw->width,h=c->draw->height;
    glBlitFramebuffer(0,0,w,h,0,h,w,0,GL_COLOR_BUFFER_BIT,GL_NEAREST);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,draw);glBindFramebuffer(GL_READ_FRAMEBUFFER,read);
    if(scissor)glEnable(GL_SCISSOR_TEST);log_presentation(c,false);ok=1;
out:pthread_mutex_unlock(&runtime_mutex);return ok;
}

#if defined(GLADIO_HOST_X11_TEST) && !defined(__ANDROID__)
/* Test-only observation of the exported image before the host handle stub. */
GD_PUBLIC int gd_test_present_pixel(int x,int y,void* pixel){
    if(!gd_context_prepare_present())return 0;
    pthread_mutex_lock(&runtime_mutex);GDContext* c=gd_context_current();GDView* v=c?view(c,c->draw):NULL;
    if(!v){pthread_mutex_unlock(&runtime_mutex);return 0;}
    GLint read;glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&read);glBindFramebuffer(GL_READ_FRAMEBUFFER,v->presentFbo);
    glReadPixels(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);glBindFramebuffer(GL_READ_FRAMEBUFFER,read);
    pthread_mutex_unlock(&runtime_mutex);return 1;
}
#endif
