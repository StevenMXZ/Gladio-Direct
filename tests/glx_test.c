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
    int (*destroy)(Display*,Window)=dlsym(x,"XDestroyWindow");
    int (*close_display)(Display*)=dlsym(x,"XCloseDisplay");
    Display* d=open(NULL);assert(d);
    int count;GLXFBConfig* configs=glXGetFBConfigs(d,0,&count);assert(configs&&count);
    int impossible[]={GLX_SAMPLES,64,0},n;assert(!glXChooseFBConfig(d,0,impossible,&n)&&!n);
    XVisualInfo* visual=glXGetVisualFromFBConfig(d,configs[0]);assert(visual);
    int flags[]={GLX_CONTEXT_MAJOR_VERSION_ARB,3,GLX_CONTEXT_MINOR_VERSION_ARB,3,0};
    GLXContext ctx=glXCreateContextAttribsARB(d,configs[0],NULL,1,flags);assert(ctx);
    Window win=create(d,root(d),0,0,32,32,0,0,0);map(d,win);
    assert(glXMakeCurrent(d,win,ctx));
    assert(glXGetCurrentContext()==ctx&&glXGetCurrentDrawable()==win);
    unsigned long (*intern)(Display*,const char*,Bool)=dlsym(x,"XInternAtom");
    int (*get_prop)(Display*,Window,unsigned long,long,long,Bool,unsigned long,unsigned long*,int*,unsigned long*,unsigned long*,unsigned char**)=dlsym(x,"XGetWindowProperty");
    int (*xfree)(void*)=dlsym(x,"XFree");
    assert(intern&&get_prop&&xfree);
    const char* property_names[]={"_MESA_DRV","_MESA_DRV_ENGINE_NAME","_MESA_DRV_GPU_NAME"};
    const char* expected[]={"0","Gladio",NULL};
    for(int i=0;i<3;i++){
        unsigned long atom=intern(d,property_names[i],1),type=0,items=0,remaining=0;
        int format=0;unsigned char* value=NULL;
        assert(atom&&get_prop(d,win,atom,0,64,0,31,&type,&format,&items,&remaining,&value)==0);
        assert(type==31&&format==8&&items>0&&remaining==0&&value);
        if(expected[i])assert(items==strlen(expected[i])&&!memcmp(value,expected[i],items));
        xfree(value);
    }
    void* gl=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);assert(gl);
    FN(PFNGLCLEARCOLORPROC,color,"glClearColor");FN(PFNGLCLEARPROC,clear,"glClear");
    FN(PFNGLREADPIXELSPROC,read,"glReadPixels");FN(PFNGLGETERRORPROC,error,"glGetError");FN(PFNGLGETINTEGERVPROC,get,"glGetIntegerv");FN(PFNGLFLUSHPROC,flush,"glFlush");
    GLint version;get(GL_MAJOR_VERSION,&version);assert(version==3);get(GL_MINOR_VERSION,&version);assert(version==3);
    for(int i=0;i<9;i++){
        color(i%2,!(i%2),0,1);clear(GL_COLOR_BUFFER_BIT);unsigned char pixel[4];
        read(1,1,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[i%2?0:1]>240);
        glXSwapBuffers(d,win);assert(error()==0);
    }
    glXSwapIntervalEXT(d,win,0);assert(glXGetSwapIntervalMESA()==0);
    resize(d,win,48,24);glXWaitX();color(0,0,1,1);clear(GL_COLOR_BUFFER_BIT);glXSwapBuffers(d,win);
    unsigned width;glXQueryDrawable(d,win,GLX_WIDTH,&width);assert(width==48);
    color(0,0,1,1);clear(GL_COLOR_BUFFER_BIT);glXSwapBuffers(d,win);
    int pba[]={GLX_PBUFFER_WIDTH,16,GLX_PBUFFER_HEIGHT,16,0};
    GLXPbuffer red=glXCreatePbuffer(d,configs[0],pba),blue=glXCreatePbuffer(d,configs[0],pba);assert(red&&blue);
    assert(glXMakeCurrent(d,red,ctx));color(1,0,0,1);clear(GL_COLOR_BUFFER_BIT);
    assert(glXMakeCurrent(d,blue,ctx));color(0,0,1,1);clear(GL_COLOR_BUFFER_BIT);
    assert(glXMakeContextCurrent(d,red,blue,ctx));
    unsigned char pixel[4];read(1,1,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[2]>240&&pixel[0]<10);
    assert(glXGetCurrentReadDrawable()==blue);
    int single_attrs[]={GLX_DOUBLEBUFFER,0,0},single_count;
    GLXFBConfig* single_configs=glXChooseFBConfig(d,0,single_attrs,&single_count);assert(single_configs&&single_count);
    GLXContext single=glXCreateNewContext(d,single_configs[0],GLX_RGBA_TYPE,ctx,1);assert(single);
    Window front=create(d,root(d),0,0,32,32,0,0,0);map(d,front);assert(glXMakeCurrent(d,front,single));
    color(1,0,0,1);clear(GL_COLOR_BUFFER_BIT);flush();read(16,12,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[0]>240&&pixel[2]<10);
    FN(PFNGLENABLEPROC,enable,"glEnable");FN(PFNGLDISABLEPROC,disable,"glDisable");FN(PFNGLSCISSORPROC,scissor,"glScissor");
    enable(GL_SCISSOR_TEST);scissor(0,0,4,4);color(0,0,1,1);clear(GL_COLOR_BUFFER_BIT);flush();
    read(16,12,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[0]>240&&pixel[2]<10);
    read(1,1,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[2]>240&&pixel[0]<10);
    int (*present_pixel)(int,int,void*)=dlsym(gl,"gd_test_present_pixel");assert(present_pixel);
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
