#include "direct.h"
#include <GLES3/gl32.h>
#include <assert.h>
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define FN(ret, name, args)                                                    \
  ret(*name) args = dlsym(lib, #name);                                         \
  assert(name)
#define OK()                                                                   \
  do {                                                                         \
    GLenum e = glGetError();                                                   \
    if (e)                                                                     \
      fprintf(stderr, "DSA error line %d: %x\n", __LINE__, e);                 \
    assert(!e);                                                                \
  } while (0)
int main(int argc, char **argv) {
  assert(argc == 2);
  void *lib = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
  assert(lib);
  GDContext *ctx = gd_context_create(16, 16, NULL);
  assert(ctx && gd_context_make_current(ctx));
  FN(const GLubyte *, glGetString, (GLenum));
  void (*(*resolve)(const unsigned char *))(void) =
      dlsym(lib, "glXGetProcAddressARB");
  assert(resolve);
  /* Match Teardown's capability gate before loading the entire DSA group. */
  assert(strstr((const char *)glGetString(GL_EXTENSIONS),
                "GL_ARB_direct_state_access"));
  static const char *const commands[] = {
      "glBindTextureUnit",
      "glBlitNamedFramebuffer",
      "glCheckNamedFramebufferStatus",
      "glClearNamedBufferData",
      "glClearNamedBufferSubData",
      "glClearNamedFramebufferfi",
      "glClearNamedFramebufferfv",
      "glClearNamedFramebufferiv",
      "glClearNamedFramebufferuiv",
      "glCompressedTextureSubImage1D",
      "glCompressedTextureSubImage2D",
      "glCompressedTextureSubImage3D",
      "glCopyNamedBufferSubData",
      "glCopyTextureSubImage1D",
      "glCopyTextureSubImage2D",
      "glCopyTextureSubImage3D",
      "glCreateBuffers",
      "glCreateFramebuffers",
      "glCreateProgramPipelines",
      "glCreateQueries",
      "glCreateRenderbuffers",
      "glCreateSamplers",
      "glCreateTextures",
      "glCreateTransformFeedbacks",
      "glCreateVertexArrays",
      "glDisableVertexArrayAttrib",
      "glEnableVertexArrayAttrib",
      "glFlushMappedNamedBufferRange",
      "glGenerateTextureMipmap",
      "glGetCompressedTextureImage",
      "glGetNamedBufferParameteri64v",
      "glGetNamedBufferParameteriv",
      "glGetNamedBufferPointerv",
      "glGetNamedBufferSubData",
      "glGetNamedFramebufferAttachmentParameteriv",
      "glGetNamedFramebufferParameteriv",
      "glGetNamedRenderbufferParameteriv",
      "glGetQueryBufferObjecti64v",
      "glGetQueryBufferObjectiv",
      "glGetQueryBufferObjectui64v",
      "glGetQueryBufferObjectuiv",
      "glGetTextureImage",
      "glGetTextureLevelParameterfv",
      "glGetTextureLevelParameteriv",
      "glGetTextureParameterIiv",
      "glGetTextureParameterIuiv",
      "glGetTextureParameterfv",
      "glGetTextureParameteriv",
      "glGetTransformFeedbacki64_v",
      "glGetTransformFeedbacki_v",
      "glGetTransformFeedbackiv",
      "glGetVertexArrayIndexed64iv",
      "glGetVertexArrayIndexediv",
      "glGetVertexArrayiv",
      "glInvalidateNamedFramebufferData",
      "glInvalidateNamedFramebufferSubData",
      "glMapNamedBuffer",
      "glMapNamedBufferRange",
      "glNamedBufferData",
      "glNamedBufferStorage",
      "glNamedBufferSubData",
      "glNamedFramebufferDrawBuffer",
      "glNamedFramebufferDrawBuffers",
      "glNamedFramebufferParameteri",
      "glNamedFramebufferReadBuffer",
      "glNamedFramebufferRenderbuffer",
      "glNamedFramebufferTexture",
      "glNamedFramebufferTextureLayer",
      "glNamedRenderbufferStorage",
      "glNamedRenderbufferStorageMultisample",
      "glTextureBuffer",
      "glTextureBufferRange",
      "glTextureParameterIiv",
      "glTextureParameterIuiv",
      "glTextureParameterf",
      "glTextureParameterfv",
      "glTextureParameteri",
      "glTextureParameteriv",
      "glTextureStorage1D",
      "glTextureStorage2D",
      "glTextureStorage2DMultisample",
      "glTextureStorage3D",
      "glTextureStorage3DMultisample",
      "glTextureSubImage1D",
      "glTextureSubImage2D",
      "glTextureSubImage3D",
      "glTransformFeedbackBufferBase",
      "glTransformFeedbackBufferRange",
      "glUnmapNamedBuffer",
      "glVertexArrayAttribBinding",
      "glVertexArrayAttribFormat",
      "glVertexArrayAttribIFormat",
      "glVertexArrayAttribLFormat",
      "glVertexArrayBindingDivisor",
      "glVertexArrayElementBuffer",
      "glVertexArrayVertexBuffer",
      "glVertexArrayVertexBuffers",
  };
  for (unsigned i = 0; i < sizeof(commands) / sizeof(commands[0]); i++)
    assert(resolve((const unsigned char *)commands[i]));
  FN(GLenum, glGetError, (void));
  FN(void, glGetIntegerv, (GLenum, GLint *));
  FN(void, glCreateBuffers, (GLsizei, GLuint *));
  FN(GLboolean, glIsBuffer, (GLuint));
  FN(void, glBindBuffer, (GLenum, GLuint));
  FN(void, glNamedBufferData, (GLuint, GLsizeiptr, const void *, GLenum));
  FN(void, glNamedBufferSubData, (GLuint, GLintptr, GLsizeiptr, const void *));
  FN(void, glGetNamedBufferSubData, (GLuint, GLintptr, GLsizeiptr, void *));
  FN(void, glGetNamedBufferParameteriv, (GLuint, GLenum, GLint *));
  FN(void, glCopyNamedBufferSubData,
     (GLuint, GLuint, GLintptr, GLintptr, GLsizeiptr));
  FN(void *, glMapNamedBufferRange, (GLuint, GLintptr, GLsizeiptr, GLbitfield));
  FN(GLboolean, glUnmapNamedBuffer, (GLuint));
  FN(void, glClearNamedBufferData,
     (GLuint, GLenum, GLenum, GLenum, const void *));
  FN(void, glClearNamedBufferSubData,
     (GLuint, GLenum, GLintptr, GLsizeiptr, GLenum, GLenum, const void *));
  GLuint buffers[4];
  glCreateBuffers(4, buffers);
  for (unsigned i = 0; i < 4; i++)
    assert(glIsBuffer(buffers[i]));
  glBindBuffer(GL_ARRAY_BUFFER, buffers[0]);
  glBindBuffer(GL_COPY_READ_BUFFER, buffers[1]);
  glBindBuffer(GL_COPY_WRITE_BUFFER, buffers[2]);
  unsigned initial[4] = {10, 20, 30, 40}, read[4] = {0};
  glNamedBufferData(buffers[3], sizeof(initial), initial, GL_DYNAMIC_DRAW);
  OK();
  GLint v;
  glGetIntegerv(GL_COPY_WRITE_BUFFER_BINDING, &v);
  assert(v == (GLint)buffers[2]);
  glGetNamedBufferParameteriv(buffers[3], GL_BUFFER_SIZE, &v);
  assert(v == sizeof(initial));
  glGetNamedBufferSubData(buffers[3], 0, sizeof(read), read);
  assert(!memcmp(read, initial, sizeof(read)));
  OK();
  unsigned value = 77;
  glClearNamedBufferData(buffers[3], GL_R32UI, GL_RED_INTEGER, GL_UNSIGNED_INT,
                         &value);
  glGetNamedBufferSubData(buffers[3], 0, sizeof(read), read);
  for (unsigned i = 0; i < 4; i++)
    assert(read[i] == 77);
  OK();
  value = 99;
  glClearNamedBufferSubData(buffers[3], GL_R32UI, 4, 8, GL_RED_INTEGER,
                            GL_UNSIGNED_INT, &value);
  glGetNamedBufferSubData(buffers[3], 0, sizeof(read), read);
  assert(read[0] == 77 && read[1] == 99 && read[2] == 99 && read[3] == 77);
  OK();
  glClearNamedBufferSubData(buffers[3], GL_R32UI, 1, 4, GL_RED_INTEGER,
                            GL_UNSIGNED_INT, &value);
  assert(glGetError() == GL_INVALID_VALUE);
  glNamedBufferData(buffers[0], sizeof(read), NULL, GL_DYNAMIC_DRAW);
  glCopyNamedBufferSubData(buffers[3], buffers[0], 0, 0, sizeof(read));
  unsigned *mapped =
      glMapNamedBufferRange(buffers[0], 0, sizeof(read), GL_MAP_READ_BIT);
  assert(mapped && mapped[1] == 99);
  assert(glUnmapNamedBuffer(buffers[0]));
  OK();
  glGetIntegerv(GL_COPY_READ_BUFFER_BINDING, &v);
  assert(v == (GLint)buffers[1]);
  glGetIntegerv(GL_COPY_WRITE_BUFFER_BINDING, &v);
  assert(v == (GLint)buffers[2]);
  glNamedBufferData(0xffffffff, 8, NULL, GL_STATIC_DRAW);
  assert(glGetError() == GL_INVALID_OPERATION);
  assert(!glIsBuffer(0xffffffff));

  FN(void, glCreateTextures, (GLenum, GLsizei, GLuint *));
  FN(GLboolean, glIsTexture, (GLuint));
  FN(void, glTextureStorage2D, (GLuint, GLsizei, GLenum, GLsizei, GLsizei));
  FN(void, glTextureSubImage2D,
     (GLuint, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum,
      const void *));
  FN(void, glTextureParameteri, (GLuint, GLenum, GLint));
  FN(void, glGetTextureParameteriv, (GLuint, GLenum, GLint *));
  FN(void, glBindTextureUnit, (GLuint, GLuint));
  FN(void, glActiveTexture, (GLenum));
  FN(void, glBindTexture, (GLenum, GLuint));
  FN(void, glGetTextureImage, (GLuint, GLint, GLenum, GLenum, GLsizei, void *));
  FN(void, glGetTextureLevelParameteriv, (GLuint, GLint, GLenum, GLint *));
  FN(void, glPixelStorei, (GLenum, GLint));
  GLuint tex[3];
  glCreateTextures(GL_TEXTURE_2D, 3, tex);
  for (unsigned i = 0; i < 3; i++)
    assert(glIsTexture(tex[i]));
  glBindTexture(GL_TEXTURE_2D, tex[2]);
  unsigned char red[16] = {255, 0, 0, 255, 255, 0, 0, 255,
                           255, 0, 0, 255, 255, 0, 0, 255};
  for (unsigned i = 0; i < 2; i++) {
    glTextureStorage2D(tex[i], 1, GL_RGBA8, 2, 2);
    glTextureParameteri(tex[i], GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTextureParameteri(tex[i], GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  }
  glTextureSubImage2D(tex[0], 0, 0, 0, 2, 2, GL_RGBA, GL_UNSIGNED_BYTE, red);
  OK();
  glGetIntegerv(GL_TEXTURE_BINDING_2D, &v);
  assert(v == (GLint)tex[2]);
  glGetTextureLevelParameteriv(tex[0], 0, GL_TEXTURE_WIDTH, &v);
  assert(v == 2);
  glGetTextureParameteriv(tex[0], GL_TEXTURE_MIN_FILTER, &v);
  assert(v == GL_NEAREST);
  OK();
  unsigned char out[40];
  memset(out, 0x55, sizeof(out));
  glGetTextureImage(tex[0], 0, GL_RGBA, GL_UNSIGNED_BYTE, 15, out);
  assert(glGetError() == GL_INVALID_OPERATION);
  for (unsigned i = 0; i < sizeof(out); i++)
    assert(out[i] == 0x55);
  glGetTextureImage(tex[0], 0, GL_RGBA, GL_UNSIGNED_BYTE, 16, out);
  assert(!memcmp(out, red, 16) && out[16] == 0x55);
  OK();
  glActiveTexture(GL_TEXTURE0 + 3);
  glBindTextureUnit(1, tex[0]);
  glGetIntegerv(GL_ACTIVE_TEXTURE, &v);
  assert(v == GL_TEXTURE0 + 3);
  glActiveTexture(GL_TEXTURE0);

  FN(void, glCreateFramebuffers, (GLsizei, GLuint *));
  FN(GLboolean, glIsFramebuffer, (GLuint));
  FN(void, glBindFramebuffer, (GLenum, GLuint));
  FN(void, glNamedFramebufferTexture, (GLuint, GLenum, GLuint, GLint));
  FN(GLenum, glCheckNamedFramebufferStatus, (GLuint, GLenum));
  FN(void, glNamedFramebufferDrawBuffer, (GLuint, GLenum));
  FN(void, glClearNamedFramebufferfv, (GLuint, GLenum, GLint, const GLfloat *));
  FN(void, glBlitNamedFramebuffer,
     (GLuint, GLuint, GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLint,
      GLbitfield, GLenum));
  GLuint fb[3];
  glCreateFramebuffers(3, fb);
  for (unsigned i = 0; i < 3; i++)
    assert(glIsFramebuffer(fb[i]));
  glBindFramebuffer(GL_DRAW_FRAMEBUFFER, fb[2]);
  glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
  for (unsigned i = 0; i < 2; i++) {
    glNamedFramebufferTexture(fb[i], GL_COLOR_ATTACHMENT0, tex[i], 0);
    glNamedFramebufferDrawBuffer(fb[i], GL_COLOR_ATTACHMENT0);
    assert(glCheckNamedFramebufferStatus(fb[i], GL_FRAMEBUFFER) ==
           GL_FRAMEBUFFER_COMPLETE);
  }
  const GLfloat green[4] = {0, 1, 0, 1};
  glClearNamedFramebufferfv(fb[0], GL_COLOR, 0, green);
  glBlitNamedFramebuffer(fb[0], fb[1], 0, 0, 2, 2, 0, 0, 2, 2,
                         GL_COLOR_BUFFER_BIT, GL_NEAREST);
  OK();
  glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &v);
  assert(v == (GLint)fb[2]);
  glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &v);
  assert(v == 0);
  glGetTextureImage(tex[1], 0, GL_RGBA, GL_UNSIGNED_BYTE, 16, out);
  assert(out[0] == 0 && out[1] == 255 && out[2] == 0);
  OK();
  glBindFramebuffer(GL_FRAMEBUFFER, 0);

  {
    FN(void, glTextureSubImage3D,
       (GLuint, GLint, GLint, GLint, GLint, GLsizei, GLsizei, GLsizei, GLenum,
        GLenum, const void *));
    FN(void, glTextureStorage3D,
       (GLuint, GLsizei, GLenum, GLsizei, GLsizei, GLsizei));
    FN(void, glCompressedTextureSubImage3D,
       (GLuint, GLint, GLint, GLint, GLint, GLsizei, GLsizei, GLsizei, GLenum,
        GLsizei, const void *));
    FN(void, glGetCompressedTextureImage, (GLuint, GLint, GLsizei, void *));
    FN(void, glNamedFramebufferTextureLayer,
       (GLuint, GLenum, GLuint, GLint, GLint));
    FN(void, glGetNamedFramebufferAttachmentParameteriv,
       (GLuint, GLenum, GLenum, GLint *));
    FN(void, glGetIntegeri_v, (GLenum, GLuint, GLint *));
    GLuint cube, array, bc;
    glCreateTextures(GL_TEXTURE_CUBE_MAP, 1, &cube);
    glTextureStorage2D(cube, 1, GL_RGBA8, 2, 2);
    unsigned char faces[96];
    for (unsigned face = 0; face < 6; face++)
      for (unsigned j = 0; j < 4; j++) {
        unsigned at = face * 16 + j * 4;
        faces[at] = face * 30;
        faces[at + 1] = 255 - face * 30;
        faces[at + 2] = 10;
        faces[at + 3] = 255;
      }
    glTextureSubImage3D(cube, 0, 0, 0, 0, 2, 2, 6, GL_RGBA, GL_UNSIGNED_BYTE,
                        faces);
    OK();
    unsigned char packed[400];
    memset(packed, 0x55, sizeof(packed));
    glPixelStorei(GL_PACK_ROW_LENGTH, 3);
    glPixelStorei(GL_PACK_SKIP_PIXELS, 1);
    glPixelStorei(GL_PACK_SKIP_ROWS, 1);
    glPixelStorei(0x806c, 4);
    glPixelStorei(0x806b, 1);
    glGetTextureImage(cube, 0, GL_RGBA, GL_UNSIGNED_BYTE, sizeof(packed),
                      packed);
    OK();
    for (unsigned face = 0; face < 6; face++)
      for (unsigned y = 0; y < 2; y++)
        for (unsigned x = 0; x < 2; x++) {
          unsigned at = 64 + face * 48 + y * 12 + x * 4;
          assert(packed[at] == face * 30 && packed[at + 1] == 255 - face * 30 &&
                 packed[at + 2] == 10);
        }
    assert(packed[0] == 0x55 && packed[63] == 0x55 && packed[324] == 0x55);
    glPixelStorei(GL_PACK_ROW_LENGTH, 0);
    glPixelStorei(GL_PACK_SKIP_PIXELS, 0);
    glPixelStorei(GL_PACK_SKIP_ROWS, 0);
    glPixelStorei(0x806c, 0);
    glPixelStorei(0x806b, 0);
    glNamedFramebufferTextureLayer(fb[0], GL_COLOR_ATTACHMENT0, cube, 0, 3);
    assert(glCheckNamedFramebufferStatus(fb[0], GL_FRAMEBUFFER) ==
           GL_FRAMEBUFFER_COMPLETE);
    glGetNamedFramebufferAttachmentParameteriv(
        fb[0], GL_COLOR_ATTACHMENT0, GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME, &v);
    assert(v == (GLint)cube);
    OK();
    glClearNamedFramebufferfv(fb[0], GL_COLOR, 0, green);
    glGetTextureImage(cube, 0, GL_RGBA, GL_UNSIGNED_BYTE, sizeof(faces), faces);
    assert(faces[3 * 16] == 0 && faces[3 * 16 + 1] == 255 &&
           faces[2 * 16] == 60);
    OK();
    glCreateTextures(GL_TEXTURE_2D_ARRAY, 1, &array);
    glTextureStorage3D(array, 1, GL_RGBA8, 2, 2, 2);
    unsigned char layers[32];
    memcpy(layers, red, 16);
    for (unsigned k = 16; k < 32; k += 4) {
      layers[k] = 0;
      layers[k + 1] = 0;
      layers[k + 2] = 255;
      layers[k + 3] = 255;
    }
    glTextureSubImage3D(array, 0, 0, 0, 0, 2, 2, 2, GL_RGBA, GL_UNSIGNED_BYTE,
                        layers);
    OK();
    memset(packed, 0x55, sizeof(packed));
    glGetTextureImage(array, 0, GL_RGBA, GL_UNSIGNED_BYTE, sizeof(packed),
                      packed);
    assert(!memcmp(layers, packed, 32) && packed[32] == 0x55);
    OK();
    glBindTextureUnit(4, array);
    glGetIntegeri_v(GL_TEXTURE_BINDING_2D_ARRAY, 4, &v);
    assert(v == (GLint)array);
    glGetIntegerv(GL_ACTIVE_TEXTURE, &v);
    assert(v == GL_TEXTURE0);
    OK();
    glCreateTextures(GL_TEXTURE_2D_ARRAY, 1, &bc);
    glTextureStorage3D(bc, 1, 0x83f1, 4, 4, 2);
    OK();
    const unsigned char blocks[16] = {0x00, 0xf8, 0xe0, 0x07, 0, 0, 0, 0,
                                      0x1f, 0x00, 0xe0, 0x07, 0, 0, 0, 0};
    glCompressedTextureSubImage3D(bc, 0, 0, 0, 0, 4, 4, 2, 0x83f1,
                                  sizeof(blocks), blocks);
    OK();
    memset(packed, 0x55, sizeof(packed));
    glGetCompressedTextureImage(bc, 0, sizeof(packed), packed);
    assert(!memcmp(blocks, packed, sizeof(blocks)) && packed[16] == 0x55);
    OK();
    unsigned char decoded[128];
    glGetTextureImage(bc, 0, GL_RGBA, GL_UNSIGNED_BYTE, sizeof(decoded),
                      decoded);
    assert(decoded[0] > 240 && decoded[1] < 10 && decoded[2] < 10 &&
           decoded[64] < 10 && decoded[66] > 240);
    OK();
  }

  FN(void, glCreateVertexArrays, (GLsizei, GLuint *));
  FN(GLboolean, glIsVertexArray, (GLuint));
  FN(void, glBindVertexArray, (GLuint));
  FN(void, glVertexArrayVertexBuffer,
     (GLuint, GLuint, GLuint, GLintptr, GLsizei));
  FN(void, glVertexArrayAttribFormat,
     (GLuint, GLuint, GLint, GLenum, GLboolean, GLuint));
  FN(void, glVertexArrayAttribBinding, (GLuint, GLuint, GLuint));
  FN(void, glEnableVertexArrayAttrib, (GLuint, GLuint));
  FN(void, glVertexArrayElementBuffer, (GLuint, GLuint));
  FN(void, glGetVertexArrayiv, (GLuint, GLenum, GLint *));
  FN(void, glGetVertexArrayIndexediv, (GLuint, GLuint, GLenum, GLint *));
  FN(void, glGetVertexArrayIndexed64iv, (GLuint, GLuint, GLenum, GLint64 *));
  GLuint vao[2];
  glCreateVertexArrays(2, vao);
  assert(glIsVertexArray(vao[0]) && glIsVertexArray(vao[1]));
  glBindVertexArray(vao[1]);
  const GLfloat vertices[] = {-1, -1, 3, -1, -1, 3};
  glNamedBufferData(buffers[0], sizeof(vertices), vertices, GL_STATIC_DRAW);
  glVertexArrayVertexBuffer(vao[0], 2, buffers[0], 0, 2 * sizeof(GLfloat));
  glVertexArrayAttribFormat(vao[0], 0, 2, GL_FLOAT, GL_FALSE, 0);
  glVertexArrayAttribBinding(vao[0], 0, 2);
  glEnableVertexArrayAttrib(vao[0], 0);
  glVertexArrayElementBuffer(vao[0], buffers[3]);
  glGetVertexArrayiv(vao[0], GL_ELEMENT_ARRAY_BUFFER_BINDING, &v);
  assert(v == (GLint)buffers[3]);
  glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &v);
  assert(v == (GLint)vao[1]);
  glGetVertexArrayIndexediv(vao[0], 0, GL_VERTEX_ATTRIB_ARRAY_ENABLED, &v);
  assert(v == 1);
  GLint64 offset = -1;
  glGetVertexArrayIndexed64iv(vao[0], 2, GL_VERTEX_BINDING_OFFSET, &offset);
  assert(offset == 0);
  OK();
  FN(GLuint, glCreateShader, (GLenum));
  FN(void, glShaderSource,
     (GLuint, GLsizei, const GLchar *const *, const GLint *));
  FN(void, glCompileShader, (GLuint));
  FN(void, glGetShaderiv, (GLuint, GLenum, GLint *));
  FN(GLuint, glCreateProgram, (void));
  FN(void, glAttachShader, (GLuint, GLuint));
  FN(void, glLinkProgram, (GLuint));
  FN(void, glGetProgramiv, (GLuint, GLenum, GLint *));
  FN(void, glUseProgram, (GLuint));
  FN(void, glDrawArrays, (GLenum, GLint, GLsizei));
  FN(void, glReadPixels,
     (GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void *));
  FN(void, glViewport, (GLint, GLint, GLsizei, GLsizei));
  const char *vs = "#version 330\nlayout(location=0)in vec2 p;void "
                   "main(){gl_Position=vec4(p,0,1);}";
  const char *fs = "#version 330\nout vec4 c;void main(){c=vec4(0,1,0,1);}";
  GLuint shaders[2] = {glCreateShader(GL_VERTEX_SHADER),
                       glCreateShader(GL_FRAGMENT_SHADER)};
  glShaderSource(shaders[0], 1, &vs, NULL);
  glShaderSource(shaders[1], 1, &fs, NULL);
  for (unsigned i = 0; i < 2; i++) {
    glCompileShader(shaders[i]);
    glGetShaderiv(shaders[i], GL_COMPILE_STATUS, &v);
    assert(v);
  }
  GLuint program = glCreateProgram();
  glAttachShader(program, shaders[0]);
  glAttachShader(program, shaders[1]);
  glLinkProgram(program);
  glGetProgramiv(program, GL_LINK_STATUS, &v);
  assert(v);
  glBindVertexArray(vao[0]);
  glUseProgram(program);
  glViewport(0, 0, 16, 16);
  glDrawArrays(GL_TRIANGLES, 0, 3);
  glReadPixels(8, 6, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, out);
  assert(out[0] == 0 && out[1] == 255 && out[2] == 0);
  OK();

  FN(void, glCreateQueries, (GLenum, GLsizei, GLuint *));
  FN(GLboolean, glIsQuery, (GLuint));
  FN(void, glGetQueryObjectuiv, (GLuint, GLenum, GLuint *));
  FN(void, glBeginQuery, (GLenum, GLuint));
  FN(void, glEndQuery, (GLenum));
  FN(void, glGetQueryBufferObjectuiv, (GLuint, GLuint, GLenum, GLintptr));
  GLuint query, result = 42;
  glCreateQueries(GL_ANY_SAMPLES_PASSED, 1, &query);
  assert(glIsQuery(query));
  glGetQueryObjectuiv(query, GL_QUERY_RESULT_AVAILABLE, &result);
  assert(result == 1);
  glGetQueryObjectuiv(query, GL_QUERY_RESULT, &result);
  assert(result == 0);
  glGetQueryObjectuiv(query, 0x82ea, &result);
  assert(result == GL_ANY_SAMPLES_PASSED);
  OK();
  glGetQueryBufferObjectuiv(query, buffers[3], GL_QUERY_RESULT, 0);
  glGetNamedBufferSubData(buffers[3], 0, 4, &result);
  assert(result == 0);
  OK();
  glBeginQuery(GL_ANY_SAMPLES_PASSED, query);
  glDrawArrays(GL_TRIANGLES, 0, 3);
  glEndQuery(GL_ANY_SAMPLES_PASSED);
  glGetQueryObjectuiv(query, GL_QUERY_RESULT, &result);
  assert(result == 1);
  OK();
  gd_context_destroy(ctx);
  assert(gd_context_release());
  assert(gd_runtime_shutdown());
  dlclose(lib);
  puts("Named object state and pixel tests passed");
  return 0;
}
