#include "direct.h"
#include <GLES3/gl32.h>
#include <assert.h>
#include <dlfcn.h>
#include <stdio.h>
#include <string.h>
#define LOAD(type,var,name) type var=(type)dlsym(lib,name);assert(var)
static unsigned received;
static void GL_APIENTRY message(GLenum source,GLenum type,GLuint id,GLenum severity,GLsizei length,const GLchar* text,const void* user) {
    if(id==77){assert(source==GL_DEBUG_SOURCE_APPLICATION&&type==GL_DEBUG_TYPE_MARKER);
        assert(length==6&&!memcmp(text,"marker",6)&&user==&received);++received;}
}
int main(int argc,char** argv) {
    assert(argc==2);void* lib=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);assert(lib);
    GDContext* ctx=gd_context_create(8,8,NULL);assert(ctx&&gd_context_make_current(ctx));
    LOAD(PFNGLGETSTRINGPROC,string,"glGetString");assert(strstr((const char*)string(GL_EXTENSIONS),"GL_KHR_debug"));
    LOAD(PFNGLGETERRORPROC,error,"glGetError");
    LOAD(PFNGLGENTEXTURESPROC,gen,"glGenTextures");LOAD(PFNGLBINDTEXTUREPROC,bind,"glBindTexture");
    LOAD(PFNGLOBJECTLABELPROC,label,"glObjectLabel");LOAD(PFNGLGETOBJECTLABELPROC,get_label,"glGetObjectLabelKHR");
    /* Reserve real driver names without allocating desktop names. This catches
       accidental labeling of another object when the namespaces diverge. */
    void* host=dlopen("libEGL.so.1",RTLD_NOW|RTLD_LOCAL);assert(host);
    void (*(*host_proc)(const char*))(void)=dlsym(host,"eglGetProcAddress");assert(host_proc);
    PFNGLGENTEXTURESPROC native_gen=(PFNGLGENTEXTURESPROC)host_proc("glGenTextures");assert(native_gen);
    PFNGLDELETETEXTURESPROC native_delete=(PFNGLDELETETEXTURESPROC)host_proc("glDeleteTextures");assert(native_delete);
    GLuint reserved[16];native_gen(16,reserved);
    GLuint tex;gen(1,&tex);bind(GL_TEXTURE_2D,tex);
    /* Exact failing call's argument class from the dump; must return an error. */
    assert(!error());label(0x82e6,tex,-1,"texture");
    GLenum invalid=error();assert(invalid==GL_INVALID_ENUM||invalid==GL_INVALID_VALUE);
    label(GL_TEXTURE,tex,-1,"texture");char text[64];GLsizei length=0;
    get_label(GL_TEXTURE,tex,sizeof(text),&length,text);assert(length==7&&!strcmp(text,"texture"));
    {
        LOAD(PFNGLTEXIMAGE2DPROC,image,"glTexImage2D");
        LOAD(PFNGLGENFRAMEBUFFERSPROC,gen_fbo,"glGenFramebuffers");
        LOAD(PFNGLBINDFRAMEBUFFERPROC,bind_fbo,"glBindFramebuffer");
        LOAD(PFNGLFRAMEBUFFERTEXTURE2DPROC,attach,"glFramebufferTexture2D");
        LOAD(PFNGLCHECKFRAMEBUFFERSTATUSPROC,status,"glCheckFramebufferStatus");
        LOAD(PFNGLGETINTEGERVPROC,get,"glGetIntegerv");
        LOAD(PFNGLDELETEFRAMEBUFFERSPROC,delete_fbo,"glDeleteFramebuffers");
        GLuint fb;gen_fbo(1,&fb);bind_fbo(GL_FRAMEBUFFER,fb);
        assert(status(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_INCOMPLETE_MISSING_ATTACHMENT);
        image(GL_TEXTURE_2D,0,GL_RGBA8_SNORM,4,4,0,GL_RGBA,GL_BYTE,NULL);assert(!error());
        const GLbyte signedPixels[4]={-127,-64,127,0};
        image(GL_TEXTURE_2D,0,GL_RGBA8_SNORM,1,1,0,GL_RGBA,GL_BYTE,signedPixels);assert(!error());
        LOAD(PFNGLGETTEXLEVELPARAMETERIVPROC,level_parameter,"glGetTexLevelParameteriv");
        GLint componentType=0;level_parameter(GL_TEXTURE_2D,0,GL_TEXTURE_RED_TYPE,&componentType);
        assert(componentType==GL_SIGNED_NORMALIZED&&!error());
        attach(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,1);
        GLenum incomplete=status(GL_FRAMEBUFFER);assert(incomplete!=GL_FRAMEBUFFER_COMPLETE);assert(!error());
        for(unsigned i=0;i<20;i++)assert(status(GL_FRAMEBUFFER)==incomplete);
        GLint bound,active,draw,read;get(GL_TEXTURE_BINDING_2D,&bound);assert(bound==(GLint)tex);
        get(GL_ACTIVE_TEXTURE,&active);assert(active==GL_TEXTURE0);
        get(GL_DRAW_FRAMEBUFFER_BINDING,&draw);get(GL_READ_FRAMEBUFFER_BINDING,&read);
        assert(draw==(GLint)fb&&read==(GLint)fb&&!error());
        bind_fbo(GL_FRAMEBUFFER,0);delete_fbo(1,&fb);
    }
    LOAD(PFNGLGETINTEGERVPROC,integer,"glGetIntegerv");
    LOAD(PFNGLPUSHDEBUGGROUPPROC,push,"glPushDebugGroupKHR");LOAD(PFNGLPOPDEBUGGROUPPROC,pop,"glPopDebugGroup");
    GLint before,after;integer(GL_DEBUG_GROUP_STACK_DEPTH,&before);
    push(GL_DEBUG_SOURCE_APPLICATION,9,-1,"startup");integer(GL_DEBUG_GROUP_STACK_DEPTH,&after);assert(after==before+1);
    pop();integer(GL_DEBUG_GROUP_STACK_DEPTH,&after);assert(after==before);
    LOAD(PFNGLDEBUGMESSAGECALLBACKPROC,callback,"glDebugMessageCallback");
    LOAD(PFNGLDEBUGMESSAGEINSERTPROC,insert,"glDebugMessageInsertKHR");
    LOAD(PFNGLDEBUGMESSAGECONTROLPROC,control,"glDebugMessageControl");
    LOAD(PFNGLGETPOINTERVPROC,pointer,"glGetPointervKHR");
    LOAD(PFNGLENABLEPROC,enable,"glEnable");
    enable(GL_DEBUG_OUTPUT);enable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
    control(GL_DONT_CARE,GL_DONT_CARE,GL_DONT_CARE,0,NULL,GL_TRUE);
    callback(message,&received);void* user=NULL;pointer(GL_DEBUG_CALLBACK_USER_PARAM,&user);assert(user==&received);
    insert(GL_DEBUG_SOURCE_APPLICATION,GL_DEBUG_TYPE_MARKER,77,GL_DEBUG_SEVERITY_NOTIFICATION,-1,"marker");assert(received==1);
    callback(NULL,NULL);
    LOAD(PFNGLGETDEBUGMESSAGELOGPROC,get_log,"glGetDebugMessageLogKHR");
    GLenum sources[32],types[32],severities[32];GLuint ids[32];GLsizei lengths[32];char messages[4096];
    while(get_log(32,sizeof(messages),sources,types,ids,severities,lengths,messages)){}
    insert(GL_DEBUG_SOURCE_APPLICATION,GL_DEBUG_TYPE_MARKER,77,GL_DEBUG_SEVERITY_NOTIFICATION,-1,"marker");
    GLuint count=get_log(32,sizeof(messages),sources,types,ids,severities,lengths,messages);assert(count==1&&ids[0]==77);
    GLuint filtered=77;control(GL_DEBUG_SOURCE_APPLICATION,GL_DEBUG_TYPE_MARKER,GL_DONT_CARE,1,&filtered,GL_FALSE);
    insert(GL_DEBUG_SOURCE_APPLICATION,GL_DEBUG_TYPE_MARKER,77,GL_DEBUG_SEVERITY_NOTIFICATION,-1,"marker");
    assert(!get_log(32,sizeof(messages),sources,types,ids,severities,lengths,messages));
    LOAD(PFNGLFENCESYNCPROC,fence,"glFenceSync");LOAD(PFNGLDELETESYNCPROC,delete_sync,"glDeleteSync");
    LOAD(PFNGLOBJECTPTRLABELPROC,ptr_label,"glObjectPtrLabelKHR");LOAD(PFNGLGETOBJECTPTRLABELPROC,get_ptr_label,"glGetObjectPtrLabel");
    GLsync sync=fence(GL_SYNC_GPU_COMMANDS_COMPLETE,0);assert(sync);
    ptr_label(sync,-1,"sync");get_ptr_label(sync,sizeof(text),&length,text);assert(length==4&&!strcmp(text,"sync"));delete_sync(sync);
    LOAD(PFNGLDELETETEXTURESPROC,delete_tex,"glDeleteTextures");delete_tex(1,&tex);assert(!error());
    native_delete(16,reserved);dlclose(host);
    gd_context_destroy(ctx);assert(gd_context_release());assert(gd_runtime_shutdown());return 0;
}
