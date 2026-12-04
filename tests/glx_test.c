#include "glx_client.h"
#include <assert.h>
#include <stdbool.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#define FN(type,var,name) type var=(type)dlsym(gl,name);assert(var)
/* SDL's desktop GL 3+ attachment names and legacy GL 2.x bit queries. */
static void check_default_bits(PFNGLGETFRAMEBUFFERATTACHMENTPARAMETERIVPROC attachment,
                               PFNGLGETINTEGERVPROC get,PFNGLGETERRORPROC error){
    const GLenum legacy[]={0x0D52,0x0D53,0x0D54,0x0D55,0x0D56,0x0D57};
    const GLenum names[]={0x0402,0x0402,0x0402,0x0402,GL_DEPTH,GL_STENCIL};
    const GLenum sizes[]={GL_FRAMEBUFFER_ATTACHMENT_RED_SIZE,GL_FRAMEBUFFER_ATTACHMENT_GREEN_SIZE,
        GL_FRAMEBUFFER_ATTACHMENT_BLUE_SIZE,GL_FRAMEBUFFER_ATTACHMENT_ALPHA_SIZE,
        GL_FRAMEBUFFER_ATTACHMENT_DEPTH_SIZE,GL_FRAMEBUFFER_ATTACHMENT_STENCIL_SIZE};
    const GLint minimum[]={8,8,8,8,24,8};
    for(unsigned i=0;i<6;i++){
        GLint bits=-1,value=-1,read_bits=-1;
        attachment(GL_FRAMEBUFFER,names[i],sizes[i],&bits);
        assert(!error()&&bits>=minimum[i]);
        attachment(GL_READ_FRAMEBUFFER,names[i],sizes[i],&read_bits);
        assert(!error()&&read_bits>=minimum[i]);
        get(legacy[i],&value);assert(!error()&&value==bits);
    }
}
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
    /* Wine keeps visuals matching the desktop depth. BFG requests alpha 8,
       so an RGBA8 format must exist even for an opaque depth-24 X visual. */
    int bfg_attrs[]={GLX_DOUBLEBUFFER,1,GLX_RED_SIZE,8,GLX_GREEN_SIZE,8,
        GLX_BLUE_SIZE,8,GLX_ALPHA_SIZE,8,GLX_DEPTH_SIZE,24,GLX_STENCIL_SIZE,8,
        GLX_SAMPLE_BUFFERS,0,GLX_SAMPLES,0,0};
    int bfg_count=0;GLXFBConfig* bfg=glXChooseFBConfig(d,0,bfg_attrs,&bfg_count);assert(bfg&&bfg_count);
    bool desktop_rgba=false;
    for(int i=0;i<bfg_count;i++) {
        XVisualInfo* v=glXGetVisualFromFBConfig(d,bfg[i]);assert(v);
        int alpha=0,bits=0;assert(!glXGetFBConfigAttrib(d,bfg[i],GLX_ALPHA_SIZE,&alpha));
        assert(!glXGetFBConfigAttrib(d,bfg[i],GLX_BUFFER_SIZE,&bits));assert(alpha==8&&bits==32);
        desktop_rgba|=v->depth==24;free(v);
    }
    free(bfg);assert(desktop_rgba);
    int impossible[]={GLX_SAMPLES,64,0},n;assert(!glXChooseFBConfig(d,0,impossible,&n)&&!n);
    XVisualInfo* visual=glXGetVisualFromFBConfig(d,configs[0]);assert(visual);
    GLXContext ctx=glXCreateNewContext(d,configs[0],GLX_RGBA_TYPE,NULL,1);assert(ctx);
    Window win=create(d,root(d),0,0,32,32,0,0,0);map(d,win);
    assert(glXMakeCurrent(d,win,ctx));
    assert(glXGetCurrentContext()==ctx&&glXGetCurrentDrawable()==win);
    void* gl=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);assert(gl);
    FN(PFNGLCLEARCOLORPROC,color,"glClearColor");FN(PFNGLCLEARPROC,clear,"glClear");
    FN(PFNGLREADPIXELSPROC,read,"glReadPixels");FN(PFNGLGETERRORPROC,error,"glGetError");FN(PFNGLGETINTEGERVPROC,get,"glGetIntegerv");FN(PFNGLFLUSHPROC,flush,"glFlush");
    FN(PFNGLGETFRAMEBUFFERATTACHMENTPARAMETERIVPROC,attachment_bits,"glGetFramebufferAttachmentParameteriv");
    check_default_bits(attachment_bits,get,error);
    void (*draw_buffer)(GLenum)=dlsym(gl,"glDrawBuffer");assert(draw_buffer);
    FN(PFNGLDRAWBUFFERSPROC,draw_buffers,"glDrawBuffers");
    const GLenum default_buffers[2]={0x0405,GL_NONE};
    draw_buffers(2,default_buffers);assert(!error());
    draw_buffer(0x0405);assert(!error()); /* BACK on translated default FBO */
    draw_buffer(0x0404);assert(!error()); /* FRONT may migrate the target */
    draw_buffer(0x0405);assert(!error());
    color(0,0,0,.25f);clear(GL_COLOR_BUFFER_BIT);
    unsigned char rgba_alpha[4];read(16,16,1,1,GL_RGBA,GL_UNSIGNED_BYTE,rgba_alpha);
    assert(rgba_alpha[3]>=63&&rgba_alpha[3]<=65);assert(!error());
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
    if(getenv("GLADIO_TEST_ASYNC_SWAP")) {
        unsigned (*outstanding)(void)=dlsym(gl,"gd_test_outstanding_presents");assert(outstanding);
        int (*completed)(void)=dlsym(gl,"gd_test_last_present_complete");assert(completed);
        for(unsigned i=0;i<3;i++) {
            color(i==0,i==1,i==2,1);clear(GL_COLOR_BUFFER_BIT);glXSwapBuffers(d,win);
            assert(!completed());
            unsigned busy=outstanding();assert(busy>0&&busy<=3);
        }
        assert(!error());
    }
    if(getenv("GLADIO_TEST_DIRECT")){
        int (*supported)(void)=dlsym(gl,"gd_test_direct_supported");
        int (*is_direct)(void)=dlsym(gl,"gd_test_direct_active");
        int (*present)(int,int,void*)=dlsym(gl,"gd_test_present_pixel");
        assert(supported&&is_direct&&present);
        if(supported()){
            FN(PFNGLENABLEPROC,enable_direct,"glEnable");FN(PFNGLDISABLEPROC,disable_direct,"glDisable");
            FN(PFNGLSCISSORPROC,scissor_direct,"glScissor");FN(PFNGLVIEWPORTPROC,viewport_direct,"glViewport");
            void (*begin)(GLenum)=dlsym(gl,"glBegin");void (*end)(void)=dlsym(gl,"glEnd");
            void (*vertex)(GLfloat,GLfloat)=dlsym(gl,"glVertex2f");
            void (*vertexColor)(GLfloat,GLfloat,GLfloat,GLfloat)=dlsym(gl,"glColor4f");
            assert(begin&&end&&vertex&&vertexColor);
            void (*initial_depth)(double)=dlsym(gl,"glClearDepth");assert(initial_depth);
            FN(PFNGLDEPTHFUNCPROC,depth_func,"glDepthFunc");
            FN(PFNGLDEPTHMASKPROC,depth_mask,"glDepthMask");
            void (*vertex3)(GLfloat,GLfloat,GLfloat)=dlsym(gl,"glVertex3f");assert(vertex3);
            initial_depth(.25);clear(GL_DEPTH_BUFFER_BIT);
            FN(PFNGLCLEARSTENCILPROC,initial_stencil,"glClearStencil");
            initial_stencil(3);clear(GL_STENCIL_BUFFER_BIT);
            color(1,0,0,1);clear(GL_COLOR_BUFFER_BIT);glXSwapBuffers(d,win);assert(is_direct());
            check_default_bits(attachment_bits,get,error);
            /* Rejected make-current requests leave the current backbuffer alone. */
            assert(!glXMakeContextCurrent(d, win, win, NULL));
            assert(!glXMakeContextCurrent(d, 0, win, ctx));
            assert(is_direct());
            /* Swap exchanges color only. Retain a stencil mask across more
               than one complete rotation of the three presentation images. */
            unsigned char stencil_pixel[4];
            FN(PFNGLSTENCILFUNCPROC,stencil_func,"glStencilFunc");
            FN(PFNGLSTENCILOPPROC,stencil_op,"glStencilOp");
            disable_direct(GL_SCISSOR_TEST);
            enable_direct(GL_DEPTH_TEST);depth_func(GL_LESS);depth_mask(GL_FALSE);
            enable_direct(GL_STENCIL_TEST);stencil_func(GL_EQUAL,3,0xff);
            stencil_op(GL_KEEP,GL_KEEP,GL_KEEP);
            for(int frame=0;frame<7;frame++) {
                color(1,0,0,1);clear(GL_COLOR_BUFFER_BIT);
                vertexColor(0,1,0,1);
                begin(GL_TRIANGLES);vertex3(-1,-1,-.75f);vertex3(3,-1,-.75f);vertex3(-1,3,-.75f);end();
                vertexColor(0,0,1,1);
                begin(GL_TRIANGLES);vertex3(-1,-1,0);vertex3(3,-1,0);vertex3(-1,3,0);end();
                glXSwapBuffers(d,win);assert(is_direct()&&!error());
                assert(present(16,16,stencil_pixel)&&stencil_pixel[1]>240&&stencil_pixel[0]<10);
            }
            disable_direct(GL_STENCIL_TEST);disable_direct(GL_DEPTH_TEST);depth_mask(GL_TRUE);initial_depth(1);

            for(int i=0;i<8;i++){
                disable_direct(GL_SCISSOR_TEST);color(1,0,0,1);clear(GL_COLOR_BUFFER_BIT);
                enable_direct(GL_SCISSOR_TEST);scissor_direct(0,0,4,4);
                viewport_direct(1,2,20,24);
                GLint v[4];get(GL_VIEWPORT,v);assert(v[0]==1&&v[1]==2&&v[2]==20&&v[3]==24);
                get(GL_SCISSOR_BOX,v);assert(v[1]==0&&v[3]==4);
                color(0,0,1,1);clear(GL_COLOR_BUFFER_BIT);glXSwapBuffers(d,win);
                assert(is_direct()&&!error());
                unsigned char p[4];assert(present(1,0,p)&&p[0]>240&&p[2]<10);
                assert(present(1,31,p)&&p[2]>240&&p[0]<10);
            }
            /* Clip-control must preserve CCW front faces and rasterize
               legacy vertices into the correct physical image rows. */
            disable_direct(GL_SCISSOR_TEST);viewport_direct(0,0,32,32);
            color(1,0,0,1);clear(GL_COLOR_BUFFER_BIT);
            enable_direct(GL_CULL_FACE);vertexColor(0,0,1,1);
            begin(GL_TRIANGLES);vertex(-1,-1);vertex(1,-1);vertex(-1,-0.5f);end();
            glXSwapBuffers(d,win);
            unsigned char p[4];assert(is_direct()&&!error());
            assert(present(1,31,p)&&p[2]>240&&p[0]<10);
            assert(present(1,0,p)&&p[0]>240&&p[2]<10);
            disable_direct(GL_CULL_FACE);
            /* Offscreen FBO remains lower-left; mixed blit reverses only
               the destination endpoints. */
            FN(PFNGLGENFRAMEBUFFERSPROC,gen_fbo,"glGenFramebuffers");
            FN(PFNGLBINDFRAMEBUFFERPROC,bind_fbo,"glBindFramebuffer");
            FN(PFNGLGENRENDERBUFFERSPROC,gen_rb,"glGenRenderbuffers");
            FN(PFNGLBINDRENDERBUFFERPROC,bind_rb,"glBindRenderbuffer");
            FN(PFNGLRENDERBUFFERSTORAGEPROC,storage_rb,"glRenderbufferStorage");
            FN(PFNGLFRAMEBUFFERRENDERBUFFERPROC,attach_rb,"glFramebufferRenderbuffer");
            FN(PFNGLBLITFRAMEBUFFERPROC,blit_direct,"glBlitFramebuffer");
            FN(PFNGLDELETEFRAMEBUFFERSPROC,delete_fbo,"glDeleteFramebuffers");
            FN(PFNGLDELETERENDERBUFFERSPROC,delete_rb,"glDeleteRenderbuffers");
            GLuint fb,rb;gen_fbo(1,&fb);gen_rb(1,&rb);
            bind_rb(GL_RENDERBUFFER,rb);storage_rb(GL_RENDERBUFFER,GL_RGBA8,4,4);
            bind_fbo(GL_FRAMEBUFFER,fb);attach_rb(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,rb);
            GLint attachment_size=-1;
            attachment_bits(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_FRAMEBUFFER_ATTACHMENT_RED_SIZE,&attachment_size);
            assert(!error()&&attachment_size==8);
            color(0,1,0,1);clear(GL_COLOR_BUFFER_BIT);
            GLenum (*named_status)(GLuint,GLenum)=dlsym(gl,"glCheckNamedFramebufferStatus");assert(named_status);
            bind_fbo(GL_DRAW_FRAMEBUFFER,0);
            /* Named selection remains physically bound until the ordinary
               API restores the upper-left default target and clip state. */
            assert(named_status(fb,GL_DRAW_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
            color(1,0,0,1);clear(GL_COLOR_BUFFER_BIT);
            blit_direct(0,0,4,4,0,0,4,4,GL_COLOR_BUFFER_BIT,GL_NEAREST);
            bind_fbo(GL_FRAMEBUFFER,0);
            assert(named_status(fb,GL_DRAW_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
            glXSwapBuffers(d,win);assert(is_direct()&&!error());
            assert(present(1,31,p)&&p[1]>240&&p[0]<10);
            assert(present(1,0,p)&&p[0]>240&&p[1]<10);
            /* MSAA resolve has to use matching rectangles before the Y flip. */
            FN(PFNGLRENDERBUFFERSTORAGEMULTISAMPLEPROC,storage_ms,"glRenderbufferStorageMultisample");
            bind_rb(GL_RENDERBUFFER,rb);storage_ms(GL_RENDERBUFFER,4,GL_RGBA8,4,4);
            bind_fbo(GL_FRAMEBUFFER,fb);
            assert(named_status(fb,GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
            disable_direct(GL_SCISSOR_TEST);
            color(0,1,0,1);clear(GL_COLOR_BUFFER_BIT);
            enable_direct(GL_SCISSOR_TEST);scissor_direct(0,0,4,2);
            color(0,0,1,1);clear(GL_COLOR_BUFFER_BIT);
            disable_direct(GL_SCISSOR_TEST);
            bind_fbo(GL_DRAW_FRAMEBUFFER,0);
            blit_direct(0,0,4,4,0,0,4,4,GL_COLOR_BUFFER_BIT,GL_NEAREST);
            assert(!error());
            bind_fbo(GL_FRAMEBUFFER,0);
            glXSwapBuffers(d,win);assert(is_direct()&&!error());
            assert(present(1,31,p)&&p[2]>240&&p[1]<10);
            assert(present(1,28,p)&&p[1]>240&&p[2]<10);
            /* Offset and reversed destination bounds are legal on desktop.
               Also exercise an ordinary FBO-to-FBO resolve, not just AHB. */
            GLuint resolved,resolve_rb;gen_fbo(1,&resolved);gen_rb(1,&resolve_rb);
            bind_rb(GL_RENDERBUFFER,resolve_rb);storage_rb(GL_RENDERBUFFER,GL_RGBA8,8,8);
            bind_fbo(GL_DRAW_FRAMEBUFFER,resolved);
            attach_rb(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,resolve_rb);
            bind_fbo(GL_READ_FRAMEBUFFER,fb);
            blit_direct(0,0,4,4,2,6,6,2,GL_COLOR_BUFFER_BIT,GL_NEAREST);
            assert(!error());
            bind_fbo(GL_READ_FRAMEBUFFER,resolved);
            bind_fbo(GL_DRAW_FRAMEBUFFER,0);
            blit_direct(2,2,6,6,0,0,4,4,GL_COLOR_BUFFER_BIT,GL_NEAREST);
            bind_fbo(GL_FRAMEBUFFER,0);glXSwapBuffers(d,win);
            assert(is_direct()&&!error());
            assert(present(1,31,p)&&p[1]>240&&p[2]<10);
            assert(present(1,28,p)&&p[2]>240&&p[1]<10);
            /* Storage replacement must invalidate cached sample count. */
            bind_rb(GL_RENDERBUFFER,rb);storage_rb(GL_RENDERBUFFER,GL_RGBA8,4,4);
            bind_fbo(GL_FRAMEBUFFER,fb);color(1,0,0,1);clear(GL_COLOR_BUFFER_BIT);
            bind_fbo(GL_DRAW_FRAMEBUFFER,0);
            blit_direct(0,0,4,4,0,0,4,4,GL_COLOR_BUFFER_BIT,GL_NEAREST);
            bind_fbo(GL_FRAMEBUFFER,0);glXSwapBuffers(d,win);
            assert(is_direct()&&!error()&&present(1,31,p)&&p[0]>240&&p[1]<10);
            bind_rb(GL_RENDERBUFFER,rb);storage_ms(GL_RENDERBUFFER,4,GL_RGBA8,4,4);
            bind_fbo(GL_FRAMEBUFFER,fb);color(0,1,0,1);clear(GL_COLOR_BUFFER_BIT);
            bind_fbo(GL_DRAW_FRAMEBUFFER,0);
            blit_direct(0,0,4,4,0,0,4,4,GL_COLOR_BUFFER_BIT,GL_NEAREST);
            bind_fbo(GL_FRAMEBUFFER,0);glXSwapBuffers(d,win);
            assert(is_direct()&&!error()&&present(1,31,p)&&p[1]>240&&p[0]<10);
            delete_fbo(1,&resolved);delete_rb(1,&resolve_rb);
            delete_fbo(1,&fb);delete_rb(1,&rb);
            /* ReadPixels escapes while preserving the logical orientation. */
            color(1,0,0,1);clear(GL_COLOR_BUFFER_BIT);
            enable_direct(GL_SCISSOR_TEST);scissor_direct(0,0,4,4);color(0,0,1,1);clear(GL_COLOR_BUFFER_BIT);
            read(1,1,1,1,GL_RGBA,GL_UNSIGNED_BYTE,p);
            assert(!is_direct()&&p[2]>240&&p[0]<10&&!error());
            read(1,31,1,1,GL_RGBA,GL_UNSIGNED_BYTE,p);assert(p[0]>240&&p[2]<10);
            disable_direct(GL_SCISSOR_TEST);viewport_direct(0,0,32,32);
        }else fprintf(stderr,"GL_EXT_clip_control unavailable; direct test skipped\n");
    }
    for(int i=0;i<9;i++){
        color(i%2,!(i%2),0,1);clear(GL_COLOR_BUFFER_BIT);unsigned char pixel[4];
        read(1,1,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[i%2?0:1]>240);
        glXSwapBuffers(d,win);assert(error()==0);
    }
    if(getenv("GLADIO_TEST_SWAP_PROFILE")) {
        struct timespec first,now;
        clock_gettime(CLOCK_MONOTONIC,&first);
        do {
            color(0,1,0,1);clear(GL_COLOR_BUFFER_BIT);glXSwapBuffers(d,win);
            clock_gettime(CLOCK_MONOTONIC,&now);
        } while ((now.tv_sec-first.tv_sec)+(now.tv_nsec-first.tv_nsec)/1e9 < 2.1);
        assert(!error());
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
