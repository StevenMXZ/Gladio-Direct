#include "direct.h"
#include <GLES3/gl32.h>
#include <assert.h>
#include <dlfcn.h>
#include <math.h>
#include <stdio.h>
#define LOAD(type, var, name)                                                  \
  type var = (type)dlsym(lib, name);                                           \
  assert(var)
int main(int argc, char **argv) {
  assert(argc == 2);
  void *lib = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
  assert(lib);
  GDContext *ctx = gd_context_create(8, 8, NULL);
  assert(ctx && gd_context_make_current(ctx));
  LOAD(PFNGLGETERRORPROC, error, "glGetError");
  LOAD(PFNGLGENTEXTURESPROC, gen, "glGenTextures");
  LOAD(PFNGLBINDTEXTUREPROC, bind, "glBindTexture");
  LOAD(PFNGLTEXIMAGE2DPROC, image, "glTexImage2D");
  LOAD(PFNGLTEXSUBIMAGE2DPROC, sub, "glTexSubImage2D");
  LOAD(PFNGLTEXSTORAGE2DPROC, storage, "glTexStorage2D");
  LOAD(PFNGLGETTEXLEVELPARAMETERIVPROC, level, "glGetTexLevelParameteriv");
  LOAD(PFNGLTEXPARAMETERIPROC, param, "glTexParameteri");
  LOAD(PFNGLGENFRAMEBUFFERSPROC, genfb, "glGenFramebuffers");
  LOAD(PFNGLBINDFRAMEBUFFERPROC, bindfb, "glBindFramebuffer");
  LOAD(PFNGLFRAMEBUFFERTEXTURE2DPROC, attach, "glFramebufferTexture2D");
  LOAD(PFNGLCHECKFRAMEBUFFERSTATUSPROC, status, "glCheckFramebufferStatus");
  LOAD(PFNGLGETFRAMEBUFFERATTACHMENTPARAMETERIVPROC, attachment,
       "glGetFramebufferAttachmentParameteriv");
  LOAD(PFNGLDRAWBUFFERSPROC, drawbuffers, "glDrawBuffers");
  LOAD(PFNGLREADBUFFERPROC, readbuffer, "glReadBuffer");
  LOAD(PFNGLREADPIXELSPROC, read, "glReadPixels");
  LOAD(PFNGLCLEARBUFFERFVPROC, clear, "glClearBufferfv");
  GLuint tex[5], fb;
  gen(5, tex);
  genfb(1, &fb);
  bindfb(GL_FRAMEBUFFER, fb);
  /* Exact failed 534x301 MRT layout from the device log. */
  GLenum formats[] = {GL_SRGB8_ALPHA8, GL_RGBA8_SNORM, GL_RGBA8, GL_RG16F,
                      GL_DEPTH24_STENCIL8};
  GLenum draw[] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1,
                   GL_COLOR_ATTACHMENT2, GL_COLOR_ATTACHMENT3};
  for (int i = 0; i < 5; i++) {
    bind(GL_TEXTURE_2D, tex[i]);
    image(GL_TEXTURE_2D, 0, formats[i], 534, 301, 0,
          i == 4   ? GL_DEPTH_STENCIL
          : i == 3 ? GL_RG
                   : GL_RGBA,
          i == 4   ? GL_UNSIGNED_INT_24_8
          : i == 1 ? GL_BYTE
          : i == 3 ? GL_FLOAT
                   : GL_UNSIGNED_BYTE,
          NULL);
    assert(!error());
    attach(GL_FRAMEBUFFER, i == 4 ? GL_DEPTH_STENCIL_ATTACHMENT : draw[i],
           GL_TEXTURE_2D, tex[i], 0);
  }
  drawbuffers(4, draw);
  assert(status(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE && !error());
  const float signedValue[] = {-1, -0.5f, 1, 0};
  clear(GL_COLOR, 1, signedValue);
  readbuffer(GL_COLOR_ATTACHMENT1);
  float pixel[4];
  read(0, 0, 1, 1, GL_RGBA, GL_FLOAT, pixel);
  assert(!error() && fabsf(pixel[0] + 1) < 0.001f &&
         fabsf(pixel[1] + 0.5f) < 0.001f && fabsf(pixel[2] - 1) < 0.001f);
  GLint v;
  attachment(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1,
             GL_FRAMEBUFFER_ATTACHMENT_COMPONENT_TYPE, &v);
  assert(v == GL_SIGNED_NORMALIZED);
  bind(GL_TEXTURE_2D, tex[1]);
  level(GL_TEXTURE_2D, 0, GL_TEXTURE_INTERNAL_FORMAT, &v);
  assert(v == GL_RGBA8_SNORM);
  level(GL_TEXTURE_2D, 0, GL_TEXTURE_RED_SIZE, &v);
  assert(v == 8);
  level(GL_TEXTURE_2D, 0, GL_TEXTURE_RED_TYPE, &v);
  assert(v == GL_SIGNED_NORMALIZED);
  /* Exercise actual fragment output, not only clear/upload completeness. */
  LOAD(PFNGLCREATESHADERPROC, shader, "glCreateShader");
  LOAD(PFNGLSHADERSOURCEPROC, source, "glShaderSource");
  LOAD(PFNGLCOMPILESHADERPROC, compile, "glCompileShader");
  LOAD(PFNGLGETSHADERIVPROC, shaderiv, "glGetShaderiv");
  LOAD(PFNGLCREATEPROGRAMPROC, program, "glCreateProgram");
  LOAD(PFNGLATTACHSHADERPROC, attachshader, "glAttachShader");
  LOAD(PFNGLLINKPROGRAMPROC, link, "glLinkProgram");
  LOAD(PFNGLGETPROGRAMIVPROC, programiv, "glGetProgramiv");
  LOAD(PFNGLUSEPROGRAMPROC, use, "glUseProgram");
  LOAD(PFNGLDRAWARRAYSPROC, drawarrays, "glDrawArrays");
  LOAD(PFNGLVIEWPORTPROC, viewport, "glViewport");
  const char *vs = "#version 150\nvoid main(){vec2 "
                   "p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);gl_Position=vec4("
                   "p*2.0-1.0,0,1);}";
  const char *fs = "#version 150\nout vec4 color;void "
                   "main(){color=vec4(-0.75,-0.25,0.5,1);}";
  GLuint shaders[] = {shader(GL_VERTEX_SHADER), shader(GL_FRAGMENT_SHADER)},
         prog = program();
  for (int i = 0; i < 2; i++) {
    const char *text = i ? fs : vs;
    source(shaders[i], 1, &text, NULL);
    compile(shaders[i]);
    shaderiv(shaders[i], GL_COMPILE_STATUS, &v);
    assert(v);
    attachshader(prog, shaders[i]);
  }
  void (*bindfrag)(GLuint, GLuint, const char *) =
      dlsym(lib, "glBindFragDataLocation");
  assert(bindfrag);
  bindfrag(prog, 1, "color");
  link(prog);
  programiv(prog, GL_LINK_STATUS, &v);
  assert(v);
  use(prog);
  viewport(0, 0, 1, 1);
  drawarrays(GL_TRIANGLES, 0, 3);
  read(0, 0, 1, 1, GL_RGBA, GL_FLOAT, pixel);
  assert(!error());
  assert(fabsf(pixel[0] + 0.75f) < 0.001f && fabsf(pixel[1] + 0.25f) < 0.001f &&
         fabsf(pixel[2] - 0.5f) < 0.001f);
  use(0);
  LOAD(PFNGLDELETEPROGRAMPROC, deleteprogram, "glDeleteProgram");
  LOAD(PFNGLDELETESHADERPROC, deleteshader, "glDeleteShader");
  deleteprogram(prog);
  for (int i = 0; i < 2; i++)
    deleteshader(shaders[i]);
  const GLbyte negative[] = {-128, -64, 127, 0};
  sub(GL_TEXTURE_2D, 0, 0, 0, 1, 1, GL_RGBA, GL_BYTE, negative);
  read(0, 0, 1, 1, GL_RGBA, GL_FLOAT, pixel);
  assert(!error());
  assert(fabsf(pixel[0] + 1) < 0.001f && fabsf(pixel[1] + 64.f / 127) < 0.001f);
  LOAD(PFNGLGENBUFFERSPROC, genbuffer, "glGenBuffers");
  LOAD(PFNGLBINDBUFFERPROC, bindbuffer, "glBindBuffer");
  LOAD(PFNGLBUFFERDATAPROC, bufferdata, "glBufferData");
  LOAD(PFNGLPIXELSTOREIPROC, pixelstore, "glPixelStorei");
  LOAD(PFNGLGETINTEGERVPROC, get, "glGetIntegerv");
  LOAD(PFNGLDELETEBUFFERSPROC, deletebuffer, "glDeleteBuffers");
  GLuint pbo;
  genbuffer(1, &pbo);
  bindbuffer(GL_PIXEL_UNPACK_BUFFER, pbo);
  GLbyte rows[64] = {0};
  for (int i = 0; i < 4; i++)
    rows[24 + i] = negative[i];
  bufferdata(GL_PIXEL_UNPACK_BUFFER, sizeof(rows), rows, GL_STATIC_DRAW);
  pixelstore(GL_UNPACK_ROW_LENGTH, 4);
  pixelstore(GL_UNPACK_SKIP_PIXELS, 1);
  pixelstore(GL_UNPACK_SKIP_ROWS, 1);
  sub(GL_TEXTURE_2D, 0, 0, 0, 1, 1, GL_RGBA, GL_BYTE, (void *)4);
  get(GL_PIXEL_UNPACK_BUFFER_BINDING, &v);
  assert(v == (GLint)pbo);
  get(GL_UNPACK_SKIP_ROWS, &v);
  assert(v == 1 && !error());
  read(0, 0, 1, 1, GL_RGBA, GL_FLOAT, pixel);
  assert(!error() && fabsf(pixel[1] + 64.f / 127) < 0.001f);
  bufferdata(GL_PIXEL_UNPACK_BUFFER, 8, NULL, GL_STATIC_DRAW);
  sub(GL_TEXTURE_2D, 0, 0, 0, 1, 1, GL_RGBA, GL_BYTE, (void *)4);
  assert(error() == GL_INVALID_OPERATION);
  get(GL_PIXEL_UNPACK_BUFFER_BINDING, &v);
  assert(v == (GLint)pbo && !error());
  bindbuffer(GL_PIXEL_UNPACK_BUFFER, 0);
  deletebuffer(1, &pbo);
  pixelstore(GL_UNPACK_ROW_LENGTH, 0);
  pixelstore(GL_UNPACK_SKIP_PIXELS, 0);
  pixelstore(GL_UNPACK_SKIP_ROWS, 0);
  /* Mutable replacement must discard promotion metadata. */
  image(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  level(GL_TEXTURE_2D, 0, GL_TEXTURE_RED_TYPE, &v);
  assert(v == GL_UNSIGNED_NORMALIZED);
  GLuint immutable;
  gen(1, &immutable);
  bind(GL_TEXTURE_2D, immutable);
  storage(GL_TEXTURE_2D, 2, GL_RGBA8_SNORM, 2, 2);
  level(GL_TEXTURE_2D, 1, GL_TEXTURE_INTERNAL_FORMAT, &v);
  assert(v == GL_RGBA8_SNORM && !error());
  image(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  assert(error() == GL_INVALID_OPERATION);
  level(GL_TEXTURE_2D, 0, GL_TEXTURE_INTERNAL_FORMAT, &v);
  assert(v == GL_RGBA8_SNORM); /* failed redefine keeps metadata */
  LOAD(PFNGLDELETEFRAMEBUFFERSPROC, deletefb, "glDeleteFramebuffers");
  LOAD(PFNGLDELETETEXTURESPROC, deletetex, "glDeleteTextures");
  bindfb(GL_FRAMEBUFFER, 0);
  deletefb(1, &fb);
  deletetex(5, tex);
  deletetex(1, &immutable);
  gd_context_destroy(ctx);
  assert(gd_context_release());
  assert(gd_runtime_shutdown());
  return 0;
}
