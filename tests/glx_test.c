#include "glx_client.h"
#include <assert.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define FN(type,var,name) type var=(type)dlsym(gl,name);assert(var)
int main(int argc,char** argv){
    assert(argc==2);void* x=dlopen("libX11.so.6",RTLD_NOW|RTLD_LOCAL);assert(x);
    Display* (*open)(const char*)=dlsym(x,"XOpenDisplay");
    Window (*root)(Display*)=dlsym(x,"XDefaultRootWindow");
    Window (*create)(Display*,Window,int,int,unsigned,unsigned,unsigned,unsigned long,unsigned long)=dlsym(x,"XCreateSimpleWindow");
    int (*map)(Display*,Window)=dlsym(x,"XMapWindow");
    int (*resize)(Display*,Window,unsigned,unsigned)=dlsym(x,"XResizeWindow");
    int (*sync_display)(Display*,Bool)=dlsym(x,"XSync");
    int (*destroy)(Display*,Window)=dlsym(x,"XDestroyWindow");
    int (*close_display)(Display*)=dlsym(x,"XCloseDisplay");
    Display* d=open(NULL);assert(d);
    int count;GLXFBConfig* configs=glXGetFBConfigs(d,0,&count);assert(configs&&count);
    int impossible[]={GLX_SAMPLES,64,0},n;assert(!glXChooseFBConfig(d,0,impossible,&n)&&!n);
    XVisualInfo* visual=glXGetVisualFromFBConfig(d,configs[0]);assert(visual);
    GLXContext ctx=glXCreateNewContext(d,configs[0],GLX_RGBA_TYPE,NULL,1);assert(ctx);
    Window win=create(d,root(d),0,0,32,32,0,0,0);map(d,win);
    assert(glXMakeCurrent(d,win,ctx));
    assert(glXGetCurrentContext()==ctx&&glXGetCurrentDrawable()==win);
    void* gl=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);assert(gl);
    FN(PFNGLCLEARCOLORPROC,color,"glClearColor");FN(PFNGLCLEARPROC,clear,"glClear");
    FN(PFNGLREADPIXELSPROC,read,"glReadPixels");FN(PFNGLGETERRORPROC,error,"glGetError");FN(PFNGLGETINTEGERVPROC,get,"glGetIntegerv");FN(PFNGLFLUSHPROC,flush,"glFlush");
    GLint version;get(GL_MAJOR_VERSION,&version);assert(version==3);get(GL_MINOR_VERSION,&version);assert(version==3);
    FN(PFNGLGETSTRINGPROC,get_string,"glGetString");FN(PFNGLGETSTRINGIPROC,get_string_i,"glGetStringi");
    const char* extension_string=(const char*)get_string(GL_EXTENSIONS);
    GLint extension_count;get(GL_NUM_EXTENSIONS,&extension_count);assert(extension_count>40);
    for(int i=0;i<extension_count;i++)assert(strstr(extension_string,(const char*)get_string_i(GL_EXTENSIONS,i)));
    assert(!get_string_i(GL_EXTENSIONS,extension_count)&&error()==GL_INVALID_VALUE);
    glXSwapIntervalEXT(d,win,1);assert(glXGetSwapIntervalMESA()==1);
    unsigned long (*intern)(Display*,const char*,Bool)=dlsym(x,"XInternAtom");
    int (*get_property)(Display*,Window,unsigned long,long,long,Bool,unsigned long,
                        unsigned long*,int*,unsigned long*,unsigned long*,unsigned char**)=dlsym(x,"XGetWindowProperty");
    assert(intern&&get_property);
    unsigned long engine_atom=intern(d,"_MESA_DRV_ENGINE_NAME",0);
    unsigned long actual_type,count_items,remaining;
    int actual_format;
    unsigned char* engine=NULL;
    assert(!get_property(d,win,engine_atom,0,64,0,31,&actual_type,&actual_format,&count_items,&remaining,&engine));
    assert(actual_format==8&&count_items==6&&engine&&!memcmp(engine,"Gladio",6));
    free(engine);
    for(int i=0;i<9;i++){
        color(i%2,!(i%2),0,1);clear(GL_COLOR_BUFFER_BIT);unsigned char pixel[4];
        read(1,1,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[i%2?0:1]>240);
        glXSwapBuffers(d,win);assert(error()==0);
    }
    int (*uses_fence)(void)=dlsym(gl,"gd_test_uses_present_fence");assert(uses_fence);
    assert(uses_fence()==!getenv("GLADIO_SYNC_PRESENT"));
    glXSwapIntervalEXT(d,win,0);assert(glXGetSwapIntervalMESA()==0);
    resize(d,win,48,24);sync_display(d,0);color(0,0,1,1);clear(GL_COLOR_BUFFER_BIT);glXSwapBuffers(d,win);
    unsigned width;glXQueryDrawable(d,win,GLX_WIDTH,&width);assert(width==48);
    color(0,0,1,1);clear(GL_COLOR_BUFFER_BIT);glXSwapBuffers(d,win);
    int pba[]={GLX_PBUFFER_WIDTH,16,GLX_PBUFFER_HEIGHT,16,0};
    GLXPbuffer red=glXCreatePbuffer(d,configs[0],pba),blue=glXCreatePbuffer(d,configs[0],pba);assert(red&&blue);
    assert(glXMakeCurrent(d,red,ctx));color(1,0,0,1);clear(GL_COLOR_BUFFER_BIT);
    assert(glXMakeCurrent(d,blue,ctx));color(0,0,1,1);clear(GL_COLOR_BUFFER_BIT);
    assert(glXMakeContextCurrent(d,red,blue,ctx));
    unsigned char pixel[4];read(1,1,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[2]>240&&pixel[0]<10);
    assert(glXGetCurrentReadDrawable()==blue);
    /* Wine may blit its offscreen back buffer to FB 0 then use glFlush. */
    assert(glXMakeContextCurrent(d,win,blue,ctx));
    FN(PFNGLBLITFRAMEBUFFERPROC,blit,"glBlitFramebuffer");
    blit(0,0,16,16,0,0,48,24,GL_COLOR_BUFFER_BIT,GL_NEAREST);flush();
    int (*present_pixel)(int,int,void*)=dlsym(gl,"gd_test_present_pixel");assert(present_pixel);
    assert(present_pixel(1,1,pixel));assert(pixel[2]>240&&pixel[0]<10);
    assert(!error());
    int single_attrs[]={GLX_DOUBLEBUFFER,0,0},single_count;
    GLXFBConfig* single_configs=glXChooseFBConfig(d,0,single_attrs,&single_count);assert(single_configs&&single_count);
    GLXContext single=glXCreateNewContext(d,single_configs[0],GLX_RGBA_TYPE,ctx,1);assert(single);
    Window front=create(d,root(d),0,0,32,32,0,0,0);map(d,front);assert(glXMakeCurrent(d,front,single));
    color(1,0,0,1);clear(GL_COLOR_BUFFER_BIT);flush();read(16,12,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[0]>240&&pixel[2]<10);
    FN(PFNGLENABLEPROC,enable,"glEnable");FN(PFNGLDISABLEPROC,disable,"glDisable");FN(PFNGLSCISSORPROC,scissor,"glScissor");
    enable(GL_SCISSOR_TEST);scissor(0,0,4,4);color(0,0,1,1);clear(GL_COLOR_BUFFER_BIT);flush();
    read(16,12,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[0]>240&&pixel[2]<10);
    read(1,1,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[2]>240&&pixel[0]<10);
    /* Producer scissor state must not clip the presentation copy. Logical
       bottom blue becomes the last image row; the first row remains red. */
    assert(present_pixel(1,0,pixel));assert(pixel[0]>240&&pixel[2]<10);
    assert(present_pixel(1,31,pixel));assert(pixel[2]>240&&pixel[0]<10);
    disable(GL_SCISSOR_TEST);
    assert(glXMakeContextCurrent(d,red,blue,ctx));glXDestroyWindow(d,front);destroy(d,front);glXDestroyContext(d,single);free(single_configs);
    glXDestroyPbuffer(d,blue); /* Current targets remain alive until release. */
    glXDestroyPbuffer(d,red);glXDestroyWindow(d,win);destroy(d,win);
    glXDestroyContext(d,ctx);assert(glXGetCurrentContext()==ctx);
    assert(glXMakeCurrent(d,0,NULL));assert(!glXGetCurrentContext());
    free(visual);free(configs);assert(gd_glx_shutdown());close_display(d);return 0;
}
