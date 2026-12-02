#include "gladio.h"
#include "gl_renderer.h"
#include "gl_context.h"
#include <assert.h>

static unsigned char color;
static int reads;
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
    assert(gd_glReadPixels == read_pixels);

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
