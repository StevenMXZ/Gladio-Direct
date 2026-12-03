#include "direct.h"
#include <GLES3/gl32.h>
#include <assert.h>
#include <dlfcn.h>
#define LOAD(type, name)                                                       \
  __typeof__((type)0) name = (type)dlsym(lib, #name);                          \
  assert(name)
int main(int argc, char **argv) {
  assert(argc == 2);
  void *lib = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
  assert(lib);
  GDContext *ctx = gd_context_create(16, 16, NULL);
  assert(ctx && gd_context_make_current(ctx));
  LOAD(GLuint (*)(GLsizei), glGenLists);
  LOAD(void (*)(GLuint, GLenum), glNewList);
  LOAD(void (*)(void), glEndList);
  LOAD(void (*)(GLuint), glCallList);
  LOAD(void (*)(GLuint), glListBase);
  LOAD(void (*)(GLsizei, GLenum, const void *), glCallLists);
  LOAD(void (*)(GLuint, GLsizei), glDeleteLists);
  LOAD(GLboolean (*)(GLuint), glIsList);
  LOAD(void (*)(GLenum), glBegin);
  LOAD(void (*)(void), glEnd);
  LOAD(void (*)(GLfloat, GLfloat, GLfloat), glVertex3f);
  LOAD(void (*)(GLfloat, GLfloat, GLfloat), glColor3f);
  LOAD(void (*)(GLfloat, GLfloat, GLfloat), glNormal3f);
  LOAD(PFNGLCLEARCOLORPROC, glClearColor);
  LOAD(PFNGLCLEARPROC, glClear);
  LOAD(PFNGLREADPIXELSPROC, glReadPixels);
  LOAD(PFNGLGETERRORPROC, glGetError);
  GLuint list = glGenLists(2);
  assert(list && !glIsList(list));
  glClearColor(1, 0, 0, 1);
  glClear(GL_COLOR_BUFFER_BIT);
  glNewList(list, 0x1300);
  glColor3f(0, 1, 0);
  glNormal3f(0, 0, 1);
  glBegin(GL_TRIANGLES);
  glVertex3f(-1, -1, 0);
  glVertex3f(3, -1, 0);
  glVertex3f(-1, 3, 0);
  glEnd();
  glEndList();
  unsigned char pixel[4];
  glReadPixels(8, 8, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
  assert(pixel[0] == 255 && pixel[1] == 0 && !glGetError() && glIsList(list));
  glCallList(list);
  glReadPixels(8, 8, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
  assert(pixel[1] == 255 && pixel[0] == 0 && !glGetError());
  GDContext *shared = gd_context_create(16, 16, ctx);
  assert(shared && gd_context_make_current(shared));
  assert(glIsList(list));
  glCallList(list);
  glReadPixels(8, 8, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
  assert(pixel[1] == 255 && !glGetError());
  glNewList(list + 1, 0x1301);
  glCallList(list);
  glEndList();
  glNewList(list, 0x1300);
  glColor3f(0, 0, 1);
  glBegin(GL_TRIANGLES);
  glVertex3f(-1, -1, 0);
  glVertex3f(3, -1, 0);
  glVertex3f(-1, 3, 0);
  glEnd();
  glEndList();
  glCallList(list + 1);
  glReadPixels(8, 8, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
  assert(pixel[2] == 255 && !glGetError());
  /* CallLists resolves the base at execution, including nested lists. */
  GLuint relative = glGenLists(1);
  glListBase(0);
  glNewList(relative, 0x1300);
  const GLubyte offset = 0;
  glCallLists(1, GL_UNSIGNED_BYTE, &offset);
  glEndList();
  glListBase(list);
  glCallList(relative);
  glReadPixels(8, 8, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
  assert(pixel[2] == 255 && !glGetError());
  glDeleteLists(relative, 1);
  glDeleteLists(list, 2);
  assert(!glIsList(list) && !glIsList(list + 1));
  glCallList(list);
  assert(!glGetError());
  gd_context_destroy(shared);
  assert(gd_context_release());
  gd_context_destroy(ctx);
  assert(gd_runtime_shutdown());
}
