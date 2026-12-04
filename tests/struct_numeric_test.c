#include "direct.h"
#include <GLES3/gl32.h>
#include <assert.h>
#include <ctype.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define F(type, name)                                                          \
  type name = (type)dlsym(lib, #name);                                         \
  assert(name)
int main(int argc, char **argv) {
  assert(argc == 3);
  void *lib = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
  assert(lib);
  GDContext *ctx = gd_context_create(8, 8, NULL);
  assert(ctx && gd_context_make_current(ctx));
  F(PFNGLCREATESHADERPROC, glCreateShader);
  F(PFNGLSHADERSOURCEPROC, glShaderSource);
  F(PFNGLCOMPILESHADERPROC, glCompileShader);
  F(PFNGLGETSHADERIVPROC, glGetShaderiv);
  F(PFNGLGETSHADERINFOLOGPROC, glGetShaderInfoLog);
  F(PFNGLCREATEPROGRAMPROC, glCreateProgram);
  F(PFNGLATTACHSHADERPROC, glAttachShader);
  F(PFNGLLINKPROGRAMPROC, glLinkProgram);
  F(PFNGLGETPROGRAMIVPROC, glGetProgramiv);
  F(PFNGLGETPROGRAMINFOLOGPROC, glGetProgramInfoLog);
  F(PFNGLUSEPROGRAMPROC, glUseProgram);
  F(PFNGLDRAWARRAYSPROC, glDrawArrays);
  F(PFNGLVIEWPORTPROC, glViewport);
  F(PFNGLREADPIXELSPROC, glReadPixels);
  F(PFNGLGETERRORPROC, glGetError);
  F(PFNGLGENTEXTURESPROC, glGenTextures);
  F(PFNGLBINDTEXTUREPROC, glBindTexture);
  F(PFNGLTEXIMAGE2DPROC, glTexImage2D);
  F(PFNGLTEXPARAMETERIPROC, glTexParameteri);
  F(PFNGLDELETESHADERPROC, glDeleteShader);
  F(PFNGLDELETEPROGRAMPROC, glDeleteProgram);
  F(PFNGLDELETETEXTURESPROC, glDeleteTextures);
  void *egl = dlopen("libEGL.so.1", RTLD_NOW | RTLD_LOCAL);
  assert(egl);
  void (*(*nativeProc)(const char *))(void) = dlsym(egl, "eglGetProcAddress");
  assert(nativeProc);
  PFNGLGETSHADERSOURCEPROC nativeSource =
      (PFNGLGETSHADERSOURCEPROC)nativeProc("glGetShaderSource");
  assert(nativeSource);
  PFNGLGETSHADERIVPROC nativeShaderiv =
      (PFNGLGETSHADERIVPROC)nativeProc("glGetShaderiv");
  assert(nativeShaderiv);
  const char *vertex =
      "#version 150\nstruct vertex {vec4 color;vec4 texcoord;vec2 "
      "screencoord;};\nout vertex v;\nvoid main(){vec2 "
      "p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);gl_Position=vec4(p*2.0-1.0,0,1)"
      ";v.color=vec4(1);v.texcoord=vec4(p,1,.75);v.screencoord=p;}";
  FILE *file = fopen(argv[2], "rb");
  assert(file);
  fseek(file, 0, SEEK_END);
  long size = ftell(file);
  rewind(file);
  char *actual = calloc(size + 1, 1);
  assert(actual && fread(actual, 1, size, file) == (size_t)size);
  fclose(file);
  const char *records =
      "#version 150\nstruct Inner {vec2 coord;ivec2 dims;};\nstruct Outer "
      "{Inner data[2];};\nOuter o[2];\nout vec4 color;\n"
      "float ratio(Inner arg){return arg.coord.x/arg.dims.y;}\n"
      "void main(){o[1].data[0].coord=vec2(1,2);o[1].data[0].dims=ivec2(5,2);\n"
      "vec2 product=o[1].data[0].coord*o[1].data[0].dims;\n"
      "bool ok=product.x==5 && product.y==4 && ratio(o[1].data[0])==.5 && "
      "o[1].data[0].dims.x/o[1].data[0].dims.y==2 && (o[1].data[0].dims.x & "
      "1)==1;\n"
      "{vec2 o=vec2(3);ok=ok && o.x==3;}\n"
      "{struct Inner{ivec2 coord;};Inner local;local.coord=ivec2(5,2);ok=ok && "
      "local.coord.x/2==2;}\n"
      "color=ok?vec4(0,1,0,1):vec4(1,0,0,1);}\n";
  const char *scalar =
      "#version 150\nstruct vertex {vec4 color;vec4 texcoord;vec2 "
      "screencoord;};\nin vertex v;\nout vec4 color;\n"
      "struct IntVertex{ivec4 texcoord;};\nvoid main(){bool ok;{ivec2 "
      "v=ivec2(5,2);ok=v.x/2==2;}{IntVertex v;v.texcoord=ivec4(5,2,0,0);ok=ok "
      "&& v.texcoord.x/2==2;}color=(ok && v.texcoord.z>=0 && "
      "abs(v.texcoord.w)>.5)?vec4(0,1,0,1):vec4(1,0,0,1);}";
  const char *fragments[] = {actual, records, scalar};
  GLuint texture;
  glGenTextures(1, &texture);
  glBindTexture(GL_TEXTURE_2D, texture);
  unsigned char green[16 * 16 * 4];
  for (unsigned i = 0; i < sizeof(green); i += 4) {
    green[i] = green[i + 2] = 0;
    green[i + 1] = green[i + 3] = 255;
  }
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 16, 16, 0, GL_RGBA, GL_UNSIGNED_BYTE,
               green);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  for (unsigned test = 0; test < 3; test++) {
    GLuint shaders[] = {glCreateShader(GL_VERTEX_SHADER),
                        glCreateShader(GL_FRAGMENT_SHADER)};
    for (unsigned stage = 0; stage < 2; stage++) {
      const char *text = stage ? fragments[test] : vertex;
      glShaderSource(shaders[stage], 1, &text, NULL);
      glCompileShader(shaders[stage]);
      GLint ok;
      glGetShaderiv(shaders[stage], GL_COMPILE_STATUS, &ok);
      if (!ok) {
        char log[4096];
        glGetShaderInfoLog(shaders[stage], sizeof(log), NULL, log);
        fprintf(stderr, "case %u stage %u: %s\n", test, stage, log);
      }
      assert(ok);
    }
    GLint length = 0;
    nativeShaderiv(shaders[1], GL_SHADER_SOURCE_LENGTH, &length);
    assert(length > 0);
    char *translated = calloc(length + 1, 1);
    assert(translated);
    nativeSource(shaders[1], length, NULL, translated);
    size_t out = 0;
    for (size_t i = 0; translated[i]; i++)
      if (!isspace((unsigned char)translated[i]))
        translated[out++] = translated[i];
    translated[out] = 0;
    if (test == 0)
      assert(strstr(translated, "vec2(textureSize(framebuf,0))"));
    if (test == 1) {
      assert(strstr(translated, "vec2(o[1].data[0].dims)"));
      assert(strstr(translated, "float(arg.dims.y)"));
      assert(strstr(translated, "local.coord.x/2"));
      assert(strstr(translated, "o[1].data[0].dims.x/o[1].data[0].dims.y"));
    }
    if (test == 2) {
      assert(strstr(translated, "float(0)"));
      assert(strstr(translated, "v.x/2"));
      assert(strstr(translated, "v.texcoord.x/2"));
    }
    free(translated);
    GLuint program = glCreateProgram();
    for (unsigned i = 0; i < 2; i++)
      glAttachShader(program, shaders[i]);
    glLinkProgram(program);
    GLint ok;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) {
      char log[4096];
      glGetProgramInfoLog(program, sizeof(log), NULL, log);
      fprintf(stderr, "link case %u: %s\n", test, log);
    }
    assert(ok);
    glUseProgram(program);
    glViewport(0, 0, 8, 8);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    unsigned char pixel[4];
    glReadPixels(4, 3, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
    if (pixel[1] < 240 || pixel[0] > 10)
      fprintf(stderr, "case %u pixel=%u,%u,%u,%u\n", test, pixel[0], pixel[1],
              pixel[2], pixel[3]);
    assert(!glGetError() && pixel[1] > 240 && pixel[0] < 10);
    glUseProgram(0);
    glDeleteProgram(program);
    for (unsigned i = 0; i < 2; i++)
      glDeleteShader(shaders[i]);
  }
  glDeleteTextures(1, &texture);
  free(actual);
  gd_context_destroy(ctx);
  assert(gd_context_release() && gd_runtime_shutdown());
  dlclose(egl);
  return 0;
}
