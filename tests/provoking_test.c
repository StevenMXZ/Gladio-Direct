#include "direct.h"
#include <GLES3/gl32.h>
#include <assert.h>
#include <dlfcn.h>
#include <stdio.h>
#define LOAD(type, name)                                                       \
  __typeof__((type)0) name = (type)dlsym(lib, #name);                          \
  assert(name)
int main(int argc, char **argv) {
  assert(argc == 2);
  void *lib = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
  assert(lib);
  GDContext *ctx = gd_context_create(16, 16, NULL);
  assert(ctx && gd_context_make_current(ctx));
  LOAD(PFNGLCREATESHADERPROC, glCreateShader);
  LOAD(PFNGLSHADERSOURCEPROC, glShaderSource);
  LOAD(PFNGLCOMPILESHADERPROC, glCompileShader);
  LOAD(PFNGLGETSHADERIVPROC, glGetShaderiv);
  LOAD(PFNGLCREATEPROGRAMPROC, glCreateProgram);
  LOAD(PFNGLATTACHSHADERPROC, glAttachShader);
  LOAD(PFNGLLINKPROGRAMPROC, glLinkProgram);
  LOAD(PFNGLGETPROGRAMIVPROC, glGetProgramiv);
  LOAD(PFNGLUSEPROGRAMPROC, glUseProgram);
  LOAD(PFNGLDRAWARRAYSPROC, glDrawArrays);
  LOAD(PFNGLDRAWELEMENTSPROC, glDrawElements);
  LOAD(PFNGLREADPIXELSPROC, glReadPixels);
  LOAD(PFNGLGETERRORPROC, glGetError);
  LOAD(PFNGLGETINTEGERVPROC, glGetIntegerv);
  LOAD(void (*)(GLenum), glProvokingVertex);
  LOAD(PFNGLGENBUFFERSPROC, glGenBuffers);
  LOAD(PFNGLBINDBUFFERPROC, glBindBuffer);
  LOAD(PFNGLBUFFERDATAPROC, glBufferData);
  const char *vs = "#version 150\nflat out vec4 c;\nvoid main(){vec2 "
                   "p[3]=vec2[3](vec2(-1,-1),vec2(3,-1),vec2(-1,3));gl_"
                   "Position=vec4(p[gl_VertexID],0,1);c=gl_VertexID==0?vec4(1,"
                   "0,0,1):gl_VertexID==1?vec4(0,1,0,1):vec4(0,0,1,1);}";
  const char *fs =
      "#version 150\nflat in vec4 c;\nout vec4 color;\nvoid main(){color=c;}";
  GLuint v = glCreateShader(GL_VERTEX_SHADER),
         f = glCreateShader(GL_FRAGMENT_SHADER);
  GLint ok;
  glShaderSource(v, 1, &vs, NULL);
  glCompileShader(v);
  glGetShaderiv(v, GL_COMPILE_STATUS, &ok);
  assert(ok);
  glShaderSource(f, 1, &fs, NULL);
  glCompileShader(f);
  glGetShaderiv(f, GL_COMPILE_STATUS, &ok);
  assert(ok);
  GLuint p = glCreateProgram();
  glAttachShader(p, v);
  glAttachShader(p, f);
  glLinkProgram(p);
  glGetProgramiv(p, GL_LINK_STATUS, &ok);
  assert(ok);
  glUseProgram(p);
  unsigned char pixel[4];
  glDrawArrays(GL_TRIANGLES, 0, 3);
  glReadPixels(8, 8, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
  assert(pixel[2] == 255 && !glGetError());
  void (*disable_native)(void)=dlsym(lib,"gd_test_disable_native_provoking");
  assert(disable_native);disable_native();
  glProvokingVertex(0x8e4d);
  GLint convention = 0;
  glGetIntegerv(0x8e4f, &convention);
  assert(convention == 0x8e4d && !glGetError());
  for (unsigned i = 0; i < 3; i++) {
    GLenum mode = i == 0   ? GL_TRIANGLES
                  : i == 1 ? GL_TRIANGLE_STRIP
                           : GL_TRIANGLE_FAN;
    glDrawArrays(mode, 0, 3);
    glReadPixels(8, 8, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
    assert(!glGetError());
    assert(pixel[i == 2 ? 1 : 0] == 255);
  }
  GLuint ebo;
  glGenBuffers(1, &ebo);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
  GLushort indices[] = {99, 0, 1, 2};
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices,
               GL_STATIC_DRAW);
  glDrawElements(GL_TRIANGLES, 3, GL_UNSIGNED_SHORT, (void *)2);
  glReadPixels(8, 8, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
  assert(pixel[0] == 255 && !glGetError());
  GLint binding;
  glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING, &binding);
  assert(binding == (GLint)ebo);
  glProvokingVertex(0x8e4e);
  glDrawElements(GL_TRIANGLES, 3, GL_UNSIGNED_SHORT, (void *)2);
  glReadPixels(8, 8, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
  assert(pixel[2] == 255 && !glGetError());
  gd_context_destroy(ctx);
  assert(gd_context_release());
  assert(gd_runtime_shutdown());
}
