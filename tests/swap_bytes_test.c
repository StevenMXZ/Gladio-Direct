#include "direct.h"
#include <GLES3/gl32.h>
#include <assert.h>
#include <dlfcn.h>
#include <stdint.h>
#include <string.h>
#define SWAP_BYTES 0x0cf0
#define LOAD(type, n)                                                                              \
    type n = (type)dlsym(lib, #n);                                                                 \
    assert(n)
int main(int argc, char **argv) {
    assert(argc == 2);
    void *lib = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
    assert(lib);
    LOAD(PFNGLPIXELSTOREIPROC, glPixelStorei);
    LOAD(PFNGLGETINTEGERVPROC, glGetIntegerv);
    LOAD(PFNGLGETBOOLEANVPROC, glGetBooleanv);
    LOAD(PFNGLGETFLOATVPROC, glGetFloatv);
    void (*getDouble)(GLenum, double *) = dlsym(lib, "glGetDoublev");
    assert(getDouble);
    LOAD(PFNGLGENTEXTURESPROC, glGenTextures);
    LOAD(PFNGLBINDTEXTUREPROC, glBindTexture);
    LOAD(PFNGLTEXIMAGE2DPROC, glTexImage2D);
    LOAD(PFNGLTEXSUBIMAGE2DPROC, glTexSubImage2D);
    LOAD(PFNGLDELETETEXTURESPROC, glDeleteTextures);
    LOAD(PFNGLGETERRORPROC, glGetError);
    LOAD(PFNGLGENBUFFERSPROC, glGenBuffers);
    LOAD(PFNGLBINDBUFFERPROC, glBindBuffer);
    LOAD(PFNGLBUFFERDATAPROC, glBufferData);
    LOAD(PFNGLDELETEBUFFERSPROC, glDeleteBuffers);
    void (*getTexture)(GLenum, GLint, GLenum, GLenum, void *) = dlsym(lib, "glGetTexImage");
    assert(getTexture);
    GDContext *ctx = gd_context_create(32, 32, NULL);
    assert(ctx && gd_context_make_current(ctx));
    GLint iv = -1;
    GLfloat fv = -1;
    GLboolean bv = 2;
    double dv = -1;
    glGetIntegerv(SWAP_BYTES, &iv);
    assert(iv == 0);
    void (*pixelStoreFloat)(GLenum, GLfloat) = dlsym(lib, "glPixelStoref");
    assert(pixelStoreFloat);
    pixelStoreFloat(SWAP_BYTES, 0.25f);
    glGetIntegerv(SWAP_BYTES, &iv);
    assert(iv == 1);
    glPixelStorei(SWAP_BYTES, 1);
    glGetIntegerv(SWAP_BYTES, &iv);
    glGetBooleanv(SWAP_BYTES, &bv);
    glGetFloatv(SWAP_BYTES, &fv);
    getDouble(SWAP_BYTES, &dv);
    assert(iv == 1 && bv == 1 && fv == 1 && dv == 1 && glGetError() == GL_NO_ERROR);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 3);
    glPixelStorei(GL_UNPACK_SKIP_PIXELS, 1);
    glPixelStorei(GL_UNPACK_SKIP_ROWS, 1);
    unsigned char data[64] = {0};
    const unsigned char words[] = {0xf8, 0x00, 0x07, 0xe0, 0x00, 0x1f, 0xff, 0xff};
    memcpy(data + 10, words, 4);
    memcpy(data + 18, words + 4, 4);
    const unsigned char expected[] = {255, 0, 0,   255, 0,   255, 0,   255,
                                      0,   0, 255, 255, 255, 255, 255, 255};
    GLuint tex, pbo;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB565, 2, 2, 0, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, data);
    unsigned char actual[16];
    getTexture(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, actual);
    assert(!glGetError() && !memcmp(actual, expected, 16));
    /* BFG allocates storage first, then uploads swapped RGB565 subimages. */
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB565, 2, 2, 0, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, NULL);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 2, 2, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, data);
    getTexture(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, actual);
    assert(!glGetError() && !memcmp(actual, expected, 16));
    glGetIntegerv(GL_UNPACK_ROW_LENGTH, &iv);
    assert(iv == 3);
    glGetIntegerv(GL_UNPACK_SKIP_PIXELS, &iv);
    assert(iv == 1);
    glGetIntegerv(GL_UNPACK_SKIP_ROWS, &iv);
    assert(iv == 1);
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &iv);
    assert(iv == 4);
    unsigned char pboData[68] = {0};
    memcpy(pboData + 4, data, sizeof(data));
    glGenBuffers(1, &pbo);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, pbo);
    glBufferData(GL_PIXEL_UNPACK_BUFFER, sizeof(pboData), pboData, GL_STATIC_DRAW);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 2, 2, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, (void *)4);
    glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &iv);
    assert((GLuint)iv == pbo);
    getTexture(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, actual);
    assert(!glGetError() && !memcmp(actual, expected, 16));
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 2, 2, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, (void *)64);
    assert(glGetError() == GL_INVALID_OPERATION);
    glGetIntegerv(GL_UNPACK_ROW_LENGTH, &iv);
    assert(iv == 3);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
    /* Packed BGRA conversion must compose with swapping instead of bypassing it. */
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
    glPixelStorei(GL_UNPACK_SKIP_ROWS, 0);
    const unsigned char bgra[] = {0x12, 0x34, 0x56, 0x78};
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, 0x80e1, 0x8367, bgra);
    getTexture(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, actual);
    const unsigned char bgraExpected[] = {0x34, 0x56, 0x78, 0x12};
    assert(!glGetError() && !memcmp(actual, bgraExpected, 4));
    /* Ordinary byte uploads must be unchanged by SWAP_BYTES. */
    const unsigned char bytePixel[] = {23, 51, 197, 255};
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, bytePixel);
    getTexture(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, actual);
    assert(!glGetError() && !memcmp(actual, bytePixel, 4));
    /* Scalar 16-bit components swap independently inside one RGBA texel. */
    const unsigned char integerComponents[]={0x01,0x23,0x45,0x67,0x89,0xab,0xcd,0xef};
    const GLuint expectedComponents[]={0x0123,0x4567,0x89ab,0xcdef};
    GLuint components[4]={0};
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA16UI,1,1,0,GL_RGBA_INTEGER,GL_UNSIGNED_SHORT,integerComponents);
    getTexture(GL_TEXTURE_2D,0,GL_RGBA_INTEGER,GL_UNSIGNED_INT,components);
    assert(!glGetError()&&!memcmp(components,expectedComponents,sizeof(components)));
    /* Volume image stride/skip state is independent from row padding. */
    LOAD(PFNGLTEXIMAGE3DPROC, glTexImage3D);
    LOAD(PFNGLTEXSUBIMAGE3DPROC, glTexSubImage3D);
    LOAD(PFNGLGENFRAMEBUFFERSPROC, glGenFramebuffers);
    LOAD(PFNGLBINDFRAMEBUFFERPROC, glBindFramebuffer);
    LOAD(PFNGLFRAMEBUFFERTEXTURELAYERPROC, glFramebufferTextureLayer);
    LOAD(PFNGLREADPIXELSPROC, glReadPixels);
    LOAD(PFNGLDELETEFRAMEBUFFERSPROC, glDeleteFramebuffers);
    LOAD(PFNGLCHECKFRAMEBUFFERSTATUSPROC, glCheckFramebufferStatus);
    GLuint volume, fb;
    glGenTextures(1, &volume);
    glBindTexture(GL_TEXTURE_3D, volume);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 3);
    glPixelStorei(GL_UNPACK_SKIP_PIXELS, 1);
    glPixelStorei(GL_UNPACK_SKIP_ROWS, 1);
    glPixelStorei(GL_UNPACK_IMAGE_HEIGHT, 3);
    glPixelStorei(GL_UNPACK_SKIP_IMAGES, 1);
    memset(data, 0, sizeof(data));
    data[34] = 0xf8;
    data[35] = 0x00;
    data[58] = 0x07;
    data[59] = 0xe0;
    glTexImage3D(GL_TEXTURE_3D, 0, GL_RGB565, 1, 1, 2, 0, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, data);
    glTexSubImage3D(GL_TEXTURE_3D, 0, 0, 0, 0, 1, 1, 2, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, data);
    glGenFramebuffers(1, &fb);
    glBindFramebuffer(GL_FRAMEBUFFER, fb);
    for (int layer = 0; layer < 2; layer++) {
        glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, volume, 0, layer);
        assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
        glReadPixels(0, 0, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, actual);
        assert(actual[layer] > 240 && actual[1 - layer] < 10 && !glGetError());
    }
    glGetIntegerv(GL_UNPACK_IMAGE_HEIGHT, &iv);
    assert(iv == 3);
    glGetIntegerv(GL_UNPACK_SKIP_IMAGES, &iv);
    assert(iv == 1);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDeleteFramebuffers(1, &fb);
    glDeleteTextures(1, &volume);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
    glPixelStorei(GL_UNPACK_SKIP_ROWS, 0);
    glPixelStorei(GL_UNPACK_IMAGE_HEIGHT, 0);
    glPixelStorei(GL_UNPACK_SKIP_IMAGES, 0);
    glPixelStorei(SWAP_BYTES, 0);
    glGetIntegerv(SWAP_BYTES, &iv);
    assert(iv == 0 && !glGetError());
    const uint16_t native565 = 0xf800;
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB565, 1, 1, 0, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, &native565);
    getTexture(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, actual);
    assert(actual[0] > 240 && actual[1] < 10 && !glGetError());
    glDeleteTextures(1, &tex);
    glDeleteBuffers(1, &pbo);
    assert(gd_context_release());
    gd_context_destroy(ctx);
    assert(gd_runtime_shutdown());
    dlclose(lib);
    return 0;
}
