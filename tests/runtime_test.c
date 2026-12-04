#include "direct.h"
#include <GLES3/gl32.h>
#include <assert.h>
#include <dlfcn.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

#define LOAD(type, var, name) type var = (type)dlsym(library, name); assert(var)
typedef void (*Begin)(GLenum);
typedef void (*Vertex)(GLfloat,GLfloat);
typedef void (*Color)(GLfloat,GLfloat,GLfloat);
typedef void (*Void)(void);
static GDContext* owned;
static void* other_thread(void* unused) {
    (void)unused;
    assert(!gd_context_make_current(owned));
    return NULL;
}
static void* leave_current(void* value) {
    assert(gd_context_make_current(value));
    /* The TLS destructor must release ownership when this thread exits. */
    return NULL;
}
int main(int argc, char** argv) {
    assert(argc == 2);
    void* library = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL); assert(library);
    LOAD(PFNGLCLEARCOLORPROC, clear_color, "glClearColor");
    LOAD(PFNGLCLEARPROC, clear, "glClear");
    LOAD(PFNGLREADPIXELSPROC, read_pixels, "glReadPixels");
    LOAD(PFNGLVIEWPORTPROC, viewport, "glViewport");
    LOAD(PFNGLGETERRORPROC, get_error, "glGetError");
    LOAD(Begin, begin, "glBegin"); LOAD(Void, end, "glEnd");
    LOAD(Vertex, vertex, "glVertex2f"); LOAD(Color, color, "glColor3f");
    LOAD(Void, identity, "glLoadIdentity");
    assert(!gd_context_create(0, 8, NULL));
    GDContext* a = gd_context_create(32, 32, NULL);
    if (!a) { fprintf(stderr,"%s\n",gd_runtime_error()); return 1; }
    assert(gd_context_make_current(a));
    assert(!gd_runtime_shutdown());
    void (*(*proc)(const unsigned char*))(void) = dlsym(library,"glXGetProcAddressARB");
    assert(proc && (void*)proc((const unsigned char*)"glClear") == (void*)clear);
    assert(!proc((const unsigned char*)"glUnsupportedFunction"));
    assert(!proc((const unsigned char*)"eglCreateContext"));
    owned = a;
    pthread_t t; assert(!pthread_create(&t,NULL,other_thread,NULL)); pthread_join(t,NULL);
    viewport(0,0,32,32);
    clear_color(0,0,0,1); clear(GL_COLOR_BUFFER_BIT);
    void (*rotate)(GLfloat,GLfloat,GLfloat,GLfloat) = dlsym(library,"glRotatef");
    LOAD(PFNGLGETFLOATVPROC, get_float, "glGetFloatv");
    identity(); rotate(90,0,0,1);
    GLfloat matrix[16]; get_float(0x0BA6 /* GL_MODELVIEW_MATRIX */,matrix);
    assert(matrix[0] < .001f && matrix[0] > -.001f && matrix[1] > .999f);
    identity(); color(1,0,0);
    begin(GL_TRIANGLES); vertex(-1,-1); vertex(1,-1); vertex(0,1); end();
    unsigned char pixel[4];
    read_pixels(16,12,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
    fprintf(stderr,"triangle pixel: %u %u %u %u error=0x%x\n", pixel[0],pixel[1],pixel[2],pixel[3], get_error());
    assert(pixel[0] > 240 && pixel[1] < 10 && pixel[2] < 10);
    clear_color(0,1,0,1); clear(GL_COLOR_BUFFER_BIT);
    read_pixels(16,12,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
    assert(pixel[0] < 10 && pixel[1] > 240);
    assert(get_error() == GL_NO_ERROR);
    /* Destroy an unrelated initialized context while the original is
       current. Its names and pending named operations must remain isolated. */
    LOAD(PFNGLGENBUFFERSPROC,gen,"glGenBuffers");
    LOAD(PFNGLBINDBUFFERPROC,bind,"glBindBuffer");
    LOAD(PFNGLBUFFERDATAPROC,data,"glBufferData");
    LOAD(PFNGLGETBUFFERPARAMETERIVPROC,buffer_param,"glGetBufferParameteriv");
    void (*named_data)(GLuint,GLsizeiptr,const void*,GLenum)=dlsym(library,"glNamedBufferData");assert(named_data);
    GLuint original=0,unrelated=0;gen(1,&original);bind(GL_ARRAY_BUFFER,original);
    const unsigned char bytes[16]={1};data(GL_ARRAY_BUFFER,sizeof(bytes),bytes,GL_STATIC_DRAW);
    GDContext* independent=gd_context_create(16,16,NULL);assert(independent&&gd_context_make_current(independent));
    gen(1,&unrelated);bind(GL_ARRAY_BUFFER,unrelated);data(GL_ARRAY_BUFFER,4,bytes,GL_STATIC_DRAW);
    assert(gd_context_make_current(a));
    named_data(original,sizeof(bytes),bytes,GL_STATIC_DRAW);
    gd_context_destroy(independent);
    GLint buffer_size=0;buffer_param(GL_ARRAY_BUFFER,GL_BUFFER_SIZE,&buffer_size);
    assert(buffer_size==sizeof(bytes)&&!get_error());
    clear_color(0,1,0,1);clear(GL_COLOR_BUFFER_BIT);
    read_pixels(16,12,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[1]>240&&!get_error());
    /* Sharing must not depend on the creator context's lifetime. */
    GDContext* b = gd_context_create(16,16,a); assert(b);
    gd_context_destroy(a);
    assert(!gd_context_make_current(a));
    assert(gd_context_make_current(b));
    color(0,0,1); begin(GL_TRIANGLES); vertex(-1,-1); vertex(1,-1); vertex(0,1); end();
    read_pixels(8,6,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
    assert(pixel[2] > 240);
    assert(gd_context_release());
    assert(!pthread_create(&t,NULL,leave_current,b)); pthread_join(t,NULL);
    assert(gd_context_make_current(b));
    assert(gd_context_release()); gd_context_destroy(b);
    /* No stale TLS after final destruction. */
    GDContext* c = gd_context_create(8,8,NULL); assert(c);
    assert(gd_context_make_current(c));
    gd_context_destroy(c); assert(gd_context_release());
    assert(gd_runtime_shutdown());
    return 0;
}
