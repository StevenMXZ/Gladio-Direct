#include "direct.h"
#include <GLES3/gl32.h>
#include <assert.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned line_of(const char *s, const char *needle) {
  const char *p = strstr(s, needle);
  assert(p);
  unsigned n = 1;
  for (; s < p; s++)
    n += *s == '\n';
  return n;
}
int main(int argc, char **argv) {
  assert(argc == 2);
  void *lib = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
  assert(lib);
  char *(*repair)(const char *, const char *) =
      dlsym(lib, "gd_test_numeric_repair");
  assert(repair);
  GDContext *ctx = gd_context_create(8, 8, NULL);
  assert(ctx && gd_context_make_current(ctx));
  const char *source =
      "#version 320 es\nprecision highp float;\nprecision highp int;\n"
      "struct Data {vec4 texcoord;};\nData v;\nuniform sampler2D bitmap_atlas, "
      "gradient_atlas;\nout vec4 color;\n"
      "void main(){\nv.texcoord=vec4(0,0,1,.75);\nfloat l=2.0;\nint x=5,y=2;\n"
      "bool b=(v.texcoord.z >= 0 && abs(v.texcoord.w) > .5);\n"
      "float "
      "q=(v.texcoord.x+1.0)/2.0+(v.texcoord.z*2.0+1.0)/"
      "textureSize(gradient_atlas,0).y;\n"
      "float r=(1.0/max(1.0,sqrt(4.0)/l))/textureSize(gradient_atlas,0).y;\n"
      "color=(b && abs(q-1.25)<.001 && abs(r-.25)<.001 && "
      "x/y==2)?vec4(0,1,0,1):vec4(1,0,0,1);\n}\n";
  char log[2048];
  snprintf(
      log, sizeof(log),
      "ERROR: 0:%u: '>=' : wrong operand types no operation exists that takes "
      "a left-hand operand of type 'float' and a right operand of type 'const "
      "int'\n"
      "ERROR: 0:%u: '/' : wrong operand types no operation exists that takes a "
      "left-hand operand of type 'float' and a right operand of type 'int'\n"
      "ERROR: 0:%u: '/' : wrong operand types no operation exists that takes a "
      "left-hand operand of type 'float' and a right operand of type 'int'\n",
      line_of(source, "bool b="), line_of(source, "float q="),
      line_of(source, "float r="));
  char *fixed = repair(source, log);
  assert(fixed && strstr(fixed, "float(0)") &&
         strstr(fixed, "float(textureSize(gradient_atlas,0).y)") &&
         strstr(fixed, "x/y==2"));
  assert(!repair(source, "ERROR: 0:1: '/' : left-hand operand of type 'int' "
                         "and a right operand of type 'int'"));
  const char *ambiguous = "#version 320 es\nstruct Data{float f;int i;};Data "
                          "a,b;\nvoid main(){bool ok=a.f>=0 && b.i>=0;}\n";
  assert(!repair(ambiguous, "ERROR: 0:3: '>=' : left-hand operand of type "
                            "'float' and a right operand of type 'const int'"));
  assert(!repair(source, "ERROR: 0:999: '/' : left-hand operand of type "
                         "'float' and a right operand of type 'int'"));
  const char *integerRhs =
      "#version 320 es\nvoid main(){int i=5,j=2;float a=1.0;float q=a/(i/j);}";
  char *preserved =
      repair(integerRhs, "ERROR: 0:2: '/' : left-hand operand of type 'float' "
                         "and a right operand of type 'int'");
  assert(preserved && strstr(preserved, "float((i/j))"));
  free(preserved);
  assert(!repair("#version 320 es\n  # line 2\nvoid main(){float v=1.0;bool b=v>=0;}",
                 "ERROR: 0:2: '>=' : left-hand operand of type 'float' and a right operand of type 'const int'"));
  assert(!repair("#version 320 es\n#define X(a) ((a)/2)\nvoid main(){float f=X(1.0);}",
                 "ERROR: 0:2: '/' : left-hand operand of type 'float' and a right operand of type 'const int'"));
  void *egl = dlopen("libEGL.so.1", RTLD_NOW | RTLD_LOCAL);
  assert(egl);
  void (*(*getproc)(const char *))(void) = dlsym(egl, "eglGetProcAddress");
  assert(getproc);
#define N(type, name)                                                          \
  type name = (type)getproc(#name);                                            \
  assert(name)
  N(PFNGLCREATESHADERPROC, glCreateShader);
  N(PFNGLSHADERSOURCEPROC, glShaderSource);
  N(PFNGLCOMPILESHADERPROC, glCompileShader);
  N(PFNGLGETSHADERIVPROC, glGetShaderiv);
  N(PFNGLGETSHADERINFOLOGPROC, glGetShaderInfoLog);
  N(PFNGLCREATEPROGRAMPROC, glCreateProgram);
  N(PFNGLATTACHSHADERPROC, glAttachShader);
  N(PFNGLLINKPROGRAMPROC, glLinkProgram);
  N(PFNGLGETPROGRAMIVPROC, glGetProgramiv);
  N(PFNGLUSEPROGRAMPROC, glUseProgram);
  N(PFNGLDRAWARRAYSPROC, glDrawArrays);
  N(PFNGLVIEWPORTPROC, glViewport);
  N(PFNGLREADPIXELSPROC, glReadPixels);
  N(PFNGLGETERRORPROC, glGetError);
  N(PFNGLGENTEXTURESPROC, glGenTextures);
  N(PFNGLBINDTEXTUREPROC, glBindTexture);
  N(PFNGLTEXIMAGE2DPROC, glTexImage2D);
  N(PFNGLTEXPARAMETERIPROC, glTexParameteri);
  const char *vs = "#version 320 es\nvoid main(){vec2 "
                   "p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);gl_Position=vec4("
                   "p*2.0-1.0,0,1);}";
  GLuint shaders[2] = {glCreateShader(GL_VERTEX_SHADER),
                       glCreateShader(GL_FRAGMENT_SHADER)},
         program = glCreateProgram();
  for (int i = 0; i < 2; i++) {
    const char *t = i ? fixed : vs;
    glShaderSource(shaders[i], 1, &t, NULL);
    glCompileShader(shaders[i]);
    GLint ok;
    glGetShaderiv(shaders[i], GL_COMPILE_STATUS, &ok);
    if (!ok) {
      char text[2048];
      glGetShaderInfoLog(shaders[i], sizeof(text), NULL, text);
      fprintf(stderr, "%s\n", text);
    }
    assert(ok);
    glAttachShader(program, shaders[i]);
  }
  glLinkProgram(program);
  GLint ok;
  glGetProgramiv(program, GL_LINK_STATUS, &ok);
  assert(ok);
  glUseProgram(program);
  GLuint texture;
  glGenTextures(1, &texture);
  glBindTexture(GL_TEXTURE_2D, texture);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 2, 4, 0, GL_RGBA, GL_UNSIGNED_BYTE,
               NULL);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glViewport(0, 0, 8, 8);
  glDrawArrays(GL_TRIANGLES, 0, 3);
  unsigned char pixel[4];
  glReadPixels(4, 3, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
  assert(!glGetError() && pixel[1] > 240 && pixel[0] < 10);
  N(PFNGLDELETETEXTURESPROC, glDeleteTextures);
  N(PFNGLDELETEPROGRAMPROC, glDeleteProgram);
  N(PFNGLDELETESHADERPROC, glDeleteShader);
  glUseProgram(0);
  glDeleteTextures(1, &texture);
  glDeleteProgram(program);
  for (int i = 0; i < 2; i++)
    glDeleteShader(shaders[i]);
  free(fixed);
  gd_context_destroy(ctx);
  assert(gd_context_release() && gd_runtime_shutdown());
  dlclose(egl);
  return 0;
}
