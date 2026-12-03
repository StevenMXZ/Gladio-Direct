/* Godot 3.3 GLES-over-GL storage bootstrap, before canvas gl_checkerror().
   API sequence checked against Cruelty Squad build 10863142. No game assets. */
#include "direct.h"
#include <GLES3/gl32.h>
#include <assert.h>
#include <dlfcn.h>
#include <stdio.h>
#include <string.h>
#define L(t, n)                                                                \
  t n = (t)dlsym(lib, #n);                                                     \
  assert(n)
#define C(x)                                                                   \
  do {                                                                         \
    x;                                                                         \
    GLenum e = glGetError();                                                   \
    if (e)                                                                     \
      fprintf(stderr, "%s: 0x%x\n", #x, e);                                    \
    assert(e == GL_NO_ERROR);                                                  \
  } while (0)
int main(int argc, char **argv) {
  assert(argc == 2);
  void *lib = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
  if (!lib)
    return 2;
  L(PFNGLGETERRORPROC, glGetError);
  L(PFNGLGENTEXTURESPROC, glGenTextures);
  L(PFNGLBINDTEXTUREPROC, glBindTexture);
  L(PFNGLTEXIMAGE3DPROC, glTexImage3D);
  L(PFNGLTEXIMAGE2DPROC, glTexImage2D);
  L(PFNGLTEXSUBIMAGE3DPROC, glTexSubImage3D);
  L(PFNGLTEXPARAMETERIPROC, glTexParameteri);
  L(PFNGLGENERATEMIPMAPPROC, glGenerateMipmap);
  L(PFNGLENABLEPROC, glEnable);
  L(PFNGLGETINTEGERVPROC, glGetIntegerv);
  L(PFNGLGETFLOATVPROC, glGetFloatv);
  GDContext *c = gd_context_create(32, 32, NULL);
  if (!c || !gd_context_make_current(c))
    return 3;
  GLuint t[3];
  unsigned char data[192];
  memset(data, 255, sizeof(data));
  GLint i;
  GLfloat f;
  C(glGetIntegerv(GL_NUM_EXTENSIONS, &i));

  C(glGenTextures(3, t));
  C(glBindTexture(GL_TEXTURE_2D, t[0]));
  C(glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 8, 8, 0, GL_RGB, GL_UNSIGNED_BYTE,
                 data));
  C(glGenerateMipmap(GL_TEXTURE_2D));
  C(glBindTexture(GL_TEXTURE_3D, t[1]));
  C(glTexImage3D(GL_TEXTURE_3D, 0, GL_RGB, 2, 2, 2, 0, GL_RGB, GL_UNSIGNED_BYTE,
                 data));
  C(glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_BASE_LEVEL, 0));
  C(glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAX_LEVEL, 0));
  C(glBindTexture(GL_TEXTURE_2D_ARRAY, t[2]));
  C(glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGB, 8, 8, 1, 0, GL_RGB,
                 GL_UNSIGNED_BYTE, NULL));
  C(glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, 0, 8, 8, 1, GL_RGB,
                    GL_UNSIGNED_BYTE, data));
  C(glGenerateMipmap(GL_TEXTURE_2D_ARRAY));
  C(glEnable(0x884f));
  L(PFNGLGETSTRINGIPROC, glGetStringi);
  C(glGetIntegerv(GL_NUM_EXTENSIONS, &i));
  for (int j = 0; j < i; j++) {
    const char *extension = (const char *)glGetStringi(GL_EXTENSIONS, j);
    assert(extension);
    if (!strcmp(extension, "GL_EXT_texture_filter_anisotropic"))
      C(glGetFloatv(0x84ff, &f));
  }
  assert(glGetError() == GL_NO_ERROR);
  L(PFNGLGENBUFFERSPROC, glGenBuffers);
  L(PFNGLBINDBUFFERPROC, glBindBuffer);
  L(PFNGLBUFFERDATAPROC, glBufferData);
  L(PFNGLGENVERTEXARRAYSPROC, glGenVertexArrays);
  L(PFNGLBINDVERTEXARRAYPROC, glBindVertexArray);
  L(PFNGLVERTEXATTRIBPOINTERPROC, glVertexAttribPointer);
  L(PFNGLENABLEVERTEXATTRIBARRAYPROC, glEnableVertexAttribArray);
  GLuint b, v, firstBuffer;
  C(glGenBuffers(1, &b));
  firstBuffer = b;
  C(glBindBuffer(GL_ARRAY_BUFFER, b));
  C(glBufferData(GL_ARRAY_BUFFER, 64, data, GL_STATIC_DRAW));
  C(glBindBuffer(GL_ARRAY_BUFFER, 0));
  C(glGenVertexArrays(1, &v));
  C(glBindVertexArray(v));
  C(glBindBuffer(GL_ARRAY_BUFFER, b));
  C(glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 16, 0));
  C(glEnableVertexAttribArray(0));
  C(glVertexAttribPointer(4, 2, GL_FLOAT, GL_FALSE, 16, (void *)8));
  C(glEnableVertexAttribArray(4));
  C(glBindVertexArray(0));
  C(glBindBuffer(GL_ARRAY_BUFFER, 0));
  C(glGenBuffers(1, &b));
  C(glBindBuffer(GL_ARRAY_BUFFER, b));
  C(glBufferData(GL_ARRAY_BUFFER, 4096 * 1024, NULL, GL_STREAM_DRAW));
  C(glGetIntegerv(GL_MAX_CUBE_MAP_TEXTURE_SIZE, &i));
  /* The driver callback may report an error, but must never consume or replace
   * it. */
  L(PFNGLTEXSUBIMAGE2DPROC, glTexSubImage2D);
  GLuint invalidTexture;
  C(glGenTextures(1, &invalidTexture));
  C(glBindTexture(GL_TEXTURE_2D, invalidTexture));
  glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE,
                  data);
  assert(glGetError() == GL_INVALID_OPERATION);
  assert(glGetError() == GL_NO_ERROR);
  L(PFNGLGETSTRINGPROC, glGetString);
  assert(!glGetString(0));
  assert(glGetError() == GL_INVALID_ENUM);
  assert(glGetError() == GL_NO_ERROR);
  L(PFNGLDELETEBUFFERSPROC, glDeleteBuffers);
  L(PFNGLDELETETEXTURESPROC, glDeleteTextures);
  L(PFNGLDELETEVERTEXARRAYSPROC, glDeleteVertexArrays);
  C(glDeleteBuffers(1, &b));
  C(glDeleteBuffers(1, &firstBuffer));
  C(glDeleteVertexArrays(1, &v));
  C(glDeleteTextures(3, t));
  C(glDeleteTextures(1, &invalidTexture));
  assert(gd_context_release());
  gd_context_destroy(c);
  assert(gd_runtime_shutdown());
  dlclose(lib);
  return 0;
}
