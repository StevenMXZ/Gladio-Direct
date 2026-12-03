#include "gladio.h"
#include "gl_renderer.h"
#include "gl_context.h"
#include <assert.h>

static unsigned char color;
static int reads;
static unsigned enable_calls, disable_calls, error_reads;
static GLenum driver_error;
static void GL_APIENTRY enable_cap(GLenum cap) { ++enable_calls; }
static void GL_APIENTRY disable_cap(GLenum cap) { ++disable_calls; }
static GLenum GL_APIENTRY get_error(void) {
    ++error_reads;GLenum value=driver_error;driver_error=GL_NO_ERROR;return value;
}
static void noop(void) {}
static void GL_APIENTRY read_pixels(GLint x, GLint y, GLsizei w, GLsizei h,
        GLenum format, GLenum type, void* pixels) {
    assert(w == 1 && h == 1 && format == GL_RGBA && type == GL_UNSIGNED_BYTE);
    memset(pixels, color, 4);
    ++reads;
}
static GDProc resolve(const char* name, void* fail) {
    if (fail && !strcmp(name, "glReadPixels")) return NULL;
    if (!strcmp(name, "glReadPixels")) return (GDProc)read_pixels;
    if (!strcmp(name, "glEnable")) return (GDProc)enable_cap;
    if (!strcmp(name, "glDisable")) return (GDProc)disable_cap;
    if (!strcmp(name, "glGetError")) return (GDProc)get_error;
    return noop;
}

int main(void) {
    const char* missing = NULL;
    assert(!gd_load_gles(NULL, NULL, &missing));
    assert(!gd_load_gles(resolve, (void*)1, &missing));
    assert(missing && !strcmp(missing, "glReadPixels"));
    /* A failed resolution must never expose a partial dispatch table. */
    assert(!gd_glReadPixels && !gd_glBindBuffer);
    assert(gd_load_gles(resolve, NULL, &missing) && !missing);
    const char* profile = getenv("GLADIO_PROFILE");
    assert((gd_glReadPixels == read_pixels) == !(profile && !strcmp(profile,"1")));

    GLRenderer renderer = {0};
    renderer.clientState.vao = &renderer.clientState.defaultVAO;
    currentRenderer = &renderer;
    unsigned char pixels[4];
    color = 0x12;
    GLRenderer_readPixels(&renderer, 0, 0, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    assert(pixels[0] == 0x12);
    color = 0x34;
    /* Same frame and rectangle, new contents: readback must call the driver. */
    GLRenderer_readPixels(&renderer, 0, 0, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    assert(pixels[0] == 0x34 && reads == 2);

    /* Redundant valid core capabilities avoid driver calls; transitions and
       unknown enums still reach the driver. State is local to each context. */
    for(unsigned i=0;i<20;i++)GLRenderer_setCapabilityState(&renderer,GL_DEPTH_TEST,true,-1);
    assert(enable_calls==1);
    for(unsigned i=0;i<20;i++)GLRenderer_setCapabilityState(&renderer,GL_DEPTH_TEST,false,-1);
    assert(disable_calls==1);
    GLRenderer second={0};
    GLRenderer_setCapabilityState(&second,GL_DEPTH_TEST,true,-1);assert(enable_calls==2);
    GLRenderer_setCapabilityState(&renderer,0xdeadbeef,true,-1);
    GLRenderer_setCapabilityState(&renderer,0xdeadbeef,true,-1);assert(enable_calls==4);
    /* Diagnostic boundary polling preserves errors for the application and
       measures its own work instead of hiding it outside draw counters. */
    renderer.profile.enabled=true;driver_error=GL_INVALID_ENUM;
    GLRenderer_profileError(&renderer,"unit-boundary");
    assert(renderer.apiError==GL_INVALID_ENUM&&error_reads==1);
    assert(renderer.profile.metric[GD_DIAGNOSTIC].calls==1);
    GLRenderer_profileError(&renderer,"unit-boundary");assert(error_reads==1);
    GLBuffer buffer = {0};
    assert(GLBuffer_allocateMemory(&buffer, 32));
    memset(buffer.mappedData, 0x56, 32);
    assert(!GLBuffer_allocateMemory(&buffer, -1));
    assert(buffer.size == 32 && ((unsigned char*)buffer.mappedData)[31] == 0x56);
    assert(GLBuffer_allocateMemory(&buffer, 64));
    assert(buffer.size == 64);
    free(buffer.mappedData);
    return 0;
}
