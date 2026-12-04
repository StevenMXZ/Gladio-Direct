#include "direct.h"
#include <GLES3/gl32.h>
#include <assert.h>
#include <dlfcn.h>
#define FN(ret, name, args)                                                    \
  ret(*name) args = dlsym(lib, #name);                                         \
  assert(name)
int main(int argc, char **argv) {
  assert(argc == 2);
  void *lib = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
  assert(lib);
  GDContext *ctx = gd_context_create(8, 8, NULL);
  assert(ctx && gd_context_make_current(ctx));
  void *egl = dlopen("libEGL.so.1", RTLD_NOW | RTLD_LOCAL);
  assert(egl);
  void (*(*proc)(const char *))(void) = dlsym(egl, "eglGetProcAddress");
  assert(proc);
  PFNGLGETINTEGERVPROC nativeGet = (PFNGLGETINTEGERVPROC)proc("glGetIntegerv");
  assert(nativeGet);
  FN(void, glCreateBuffers, (GLsizei, GLuint *));
  FN(void, glBindBuffer, (GLenum, GLuint));
  FN(void, glNamedBufferData, (GLuint, GLsizeiptr, const void *, GLenum));
  FN(void, glNamedBufferSubData, (GLuint, GLintptr, GLsizeiptr, const void *));
  FN(void, glGetIntegerv, (GLenum, GLint *));
  FN(GLenum, glGetError, (void));
  GLuint b[2];
  glCreateBuffers(2, b);
  glBindBuffer(GL_COPY_WRITE_BUFFER, b[0]);
  unsigned value = 123;
  glNamedBufferData(b[1], sizeof(value), &value, GL_DYNAMIC_DRAW);
  GLint actual;
  nativeGet(GL_COPY_WRITE_BUFFER_BINDING, &actual);
  assert(actual == (GLint)b[1]);
  value = 456;
  glNamedBufferSubData(b[1], 0, sizeof(value), &value);
  nativeGet(GL_COPY_WRITE_BUFFER_BINDING, &actual);
  assert(actual == (GLint)b[1]);
  glGetIntegerv(GL_COPY_WRITE_BUFFER_BINDING, &actual);
  assert(actual == (GLint)b[0]);
  nativeGet(GL_COPY_WRITE_BUFFER_BINDING, &actual);
  assert(actual == (GLint)b[0]);
  assert(!glGetError());
  FN(void, glCreateVertexArrays, (GLsizei, GLuint *));
  FN(void, glBindVertexArray, (GLuint));
  FN(void, glDeleteVertexArrays, (GLsizei, const GLuint *));
  glBindBuffer(GL_COPY_READ_BUFFER, b[0]);
  GLuint vao;
  glCreateVertexArrays(1, &vao);
  glBindVertexArray(vao);
  glNamedBufferSubData(b[1], 0, sizeof(value), &value);
  glGetIntegerv(GL_COPY_WRITE_BUFFER_BINDING, &actual);
  assert(actual == (GLint)b[0]);
  GLuint temp;
  glCreateBuffers(1, &temp);
  glGetIntegerv(GL_COPY_WRITE_BUFFER_BINDING, &actual);
  assert(actual == (GLint)b[0]);
  glNamedBufferData(temp, sizeof(value), &value, GL_STATIC_DRAW);
  FN(void, glCopyNamedBufferSubData,
     (GLuint, GLuint, GLintptr, GLintptr, GLsizeiptr));
  glCopyNamedBufferSubData(b[1], temp, 0, 0, sizeof(value));
  glGetIntegerv(GL_COPY_READ_BUFFER_BINDING, &actual);
  assert(actual == (GLint)b[0]);
  glGetIntegerv(GL_COPY_WRITE_BUFFER_BINDING, &actual);
  assert(actual == (GLint)b[0]);
  void (*deleteTemp)(GLsizei, const GLuint *) = dlsym(lib, "glDeleteBuffers");
  assert(deleteTemp);
  deleteTemp(1, &temp);
  glBindVertexArray(0);
  glDeleteVertexArrays(1, &vao);
  assert(!glGetError());
  FN(void, glCreateTextures, (GLenum, GLsizei, GLuint *));
  FN(void, glBindTexture, (GLenum, GLuint));
  FN(void, glTextureStorage2D, (GLuint, GLsizei, GLenum, GLsizei, GLsizei));
  FN(void, glTextureParameteri, (GLuint, GLenum, GLint));
  FN(void, glTexParameteri, (GLenum, GLenum, GLint));
  FN(void, glGetTexParameteriv, (GLenum, GLenum, GLint *));
  GLuint t[3];
  glCreateTextures(GL_TEXTURE_2D, 3, t);
  for (int i = 0; i < 3; i++)
    glTextureStorage2D(t[i], 1, GL_RGBA8, 8, 8);
  glBindTexture(GL_TEXTURE_2D, t[0]);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  GLint old;
  nativeGet(GL_TEXTURE_BINDING_2D, &old);
  glTextureParameteri(t[1], GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  nativeGet(GL_TEXTURE_BINDING_2D, &actual);
  assert(actual != old);
  glGetTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, &actual);
  assert(actual == GL_LINEAR);
  nativeGet(GL_TEXTURE_BINDING_2D, &actual);
  assert(actual == old);
  assert(!glGetError());
  FN(void, glCreateFramebuffers, (GLsizei, GLuint *));
  FN(void, glBindFramebuffer, (GLenum, GLuint));
  FN(void, glNamedFramebufferTexture, (GLuint, GLenum, GLuint, GLint));
  FN(GLenum, glCheckNamedFramebufferStatus, (GLuint, GLenum));
  FN(void, glClearColor, (GLfloat, GLfloat, GLfloat, GLfloat));
  FN(void, glClear, (GLbitfield));
  FN(void, glClearNamedFramebufferfv, (GLuint, GLenum, GLint, const GLfloat *));
  FN(void, glReadPixels,
     (GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void *));
  FN(void, glCopyTextureSubImage2D,
     (GLuint, GLint, GLint, GLint, GLint, GLint, GLsizei, GLsizei));
  GLuint f[2];
  glCreateFramebuffers(2, f);
  for (int i = 0; i < 2; i++)
    glNamedFramebufferTexture(f[i], GL_COLOR_ATTACHMENT0, t[i], 0);
  glBindFramebuffer(GL_FRAMEBUFFER, f[0]);
  assert(glCheckNamedFramebufferStatus(f[1], GL_FRAMEBUFFER) ==
         GL_FRAMEBUFFER_COMPLETE);
  nativeGet(GL_DRAW_FRAMEBUFFER_BINDING, &actual);
  assert(actual == (GLint)f[1]);
  glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &actual);
  assert(actual == (GLint)f[0]);
  const float blue[] = {0, 0, 1, 1};
  glClearNamedFramebufferfv(f[1], GL_COLOR, 0, blue);
  glClearColor(0, 1, 0, 1);
  glClear(GL_COLOR_BUFFER_BIT);
  unsigned char pixel[4];
  glReadPixels(0, 0, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
  assert(pixel[0] == 0 && pixel[1] == 255 && pixel[2] == 0);
  /* A pending named READ selection must not leak into a texture-copy source. */
  assert(glCheckNamedFramebufferStatus(f[1], GL_READ_FRAMEBUFFER) ==
         GL_FRAMEBUFFER_COMPLETE);
  glCopyTextureSubImage2D(t[2], 0, 0, 0, 0, 0, 8, 8);
  glNamedFramebufferTexture(f[1], GL_COLOR_ATTACHMENT0, t[2], 0);
  glBindFramebuffer(GL_FRAMEBUFFER, f[1]);
  glReadPixels(0, 0, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
  assert(pixel[0] == 0 && pixel[1] == 255 && pixel[2] == 0);
  assert(!glGetError());
  glBindFramebuffer(GL_FRAMEBUFFER, f[0]);
  assert(glCheckNamedFramebufferStatus(f[1], GL_FRAMEBUFFER) ==
         GL_FRAMEBUFFER_COMPLETE);
  assert(gd_context_release() && gd_context_make_current(ctx));
  nativeGet(GL_DRAW_FRAMEBUFFER_BINDING, &actual);
  assert(actual == (GLint)f[0]);
  FN(void, glDeleteFramebuffers, (GLsizei, const GLuint *));
  FN(void, glDeleteTextures, (GLsizei, const GLuint *));
  FN(void, glDeleteBuffers, (GLsizei, const GLuint *));
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  glDeleteFramebuffers(2, f);
  glDeleteTextures(3, t);
  glDeleteBuffers(2, b);
  assert(!glGetError());
  gd_context_destroy(ctx);
  assert(gd_context_release() && gd_runtime_shutdown());
  dlclose(egl);
  return 0;
}
