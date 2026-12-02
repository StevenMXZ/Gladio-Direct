#include "direct.h"
#include <GLES3/gl32.h>
#include <assert.h>
#include <dlfcn.h>
#define FN(type,var,name) type var=(type)dlsym(gl,name);assert(var)
int main(int argc,char** argv){
    assert(argc==2);void* gl=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);assert(gl);
    FN(PFNGLGENBUFFERSPROC,gen,"glGenBuffers");FN(PFNGLBINDBUFFERPROC,bind,"glBindBuffer");FN(PFNGLBUFFERDATAPROC,data,"glBufferData");FN(PFNGLDELETEBUFFERSPROC,del,"glDeleteBuffers");FN(PFNGLISBUFFERPROC,is_buffer,"glIsBuffer");
    FN(PFNGLGENTEXTURESPROC,gen_tex,"glGenTextures");FN(PFNGLBINDTEXTUREPROC,bind_tex,"glBindTexture");FN(PFNGLTEXIMAGE2DPROC,image,"glTexImage2D");FN(PFNGLTEXPARAMETERIPROC,param,"glTexParameteri");FN(PFNGLDELETETEXTURESPROC,del_tex,"glDeleteTextures");
    FN(PFNGLENABLEPROC,enable,"glEnable");FN(PFNGLDRAWARRAYSPROC,draw,"glDrawArrays");FN(PFNGLREADPIXELSPROC,read,"glReadPixels");FN(PFNGLGETERRORPROC,error,"glGetError");
    void (*vertex_pointer)(GLint,GLenum,GLsizei,const void*)=dlsym(gl,"glVertexPointer");void (*enable_client)(GLenum)=dlsym(gl,"glEnableClientState");void (*color)(GLfloat,GLfloat,GLfloat)=dlsym(gl,"glColor3f");void (*coord)(GLfloat,GLfloat)=dlsym(gl,"glTexCoord2f");
    GDContext* a=gd_context_create(16,16,NULL);assert(a&&gd_context_make_current(a));
    GLuint buffer,texture;GLfloat vertices[]={-1,-1,1,-1,0,1};gen(1,&buffer);bind(GL_ARRAY_BUFFER,buffer);data(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_STATIC_DRAW);vertex_pointer(2,GL_FLOAT,0,0);enable_client(0x8074);
    gen_tex(1,&texture);bind_tex(GL_TEXTURE_2D,texture);param(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);param(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    unsigned char blue[]={0,0,255,255};image(GL_TEXTURE_2D,0,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,blue);enable(GL_TEXTURE_2D);color(1,1,1);coord(.5,.5);
    GDContext* b=gd_context_create(16,16,a);assert(b&&gd_context_make_current(b));
    del(1,&buffer);del_tex(1,&texture);assert(!is_buffer(buffer));assert(!error());
    assert(gd_context_make_current(a));draw(GL_TRIANGLES,0,3);unsigned char pixel[4];read(8,6,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[2]==255&&pixel[0]==0);assert(!error());
    bind(GL_ARRAY_BUFFER,0);vertex_pointer(2,GL_FLOAT,0,vertices);bind_tex(GL_TEXTURE_2D,0);
    gd_context_destroy(b);gd_context_destroy(a);assert(gd_context_release());assert(gd_runtime_shutdown());return 0;
}
