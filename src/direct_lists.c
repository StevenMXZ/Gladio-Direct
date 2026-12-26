#include "direct_api.h"
#include "display_lists.h"
#include <limits.h>
typedef struct {
  uint16_t opcode;
  uint16_t count;
  uint32_t extra;
  union {
    float f[4];
    uint32_t u[4];
  } v;
} GDListCommand;
typedef struct GDList {
  GLuint name;
  unsigned refs;
  size_t count, capacity;
  GDListCommand *commands;
  size_t extraCount, extraCapacity;
  double *extras;
  struct GDList *next;
} GDList;
struct GDListStore {
  GLuint highest;
  GDList *lists;
  pthread_mutex_t mutex;
};
GDListStore *gd_lists_create(void) {
  GDListStore *s = calloc(1, sizeof(*s));
  if (s && pthread_mutex_init(&s->mutex, NULL)) {
    free(s);
    return NULL;
  }
  return s;
}
void gd_lists_discard(void *ptr) {
  GDList *l = ptr;
  if (l) {
    free(l->commands);
    free(l->extras);
    free(l);
  }
}
void gd_lists_destroy(GDListStore *s) {
  if (!s)
    return;
  GDList *l = s->lists;
  while (l) {
    GDList *next = l->next;
    gd_lists_discard(l);
    l = next;
  }
  pthread_mutex_destroy(&s->mutex);
  free(s);
}
static GDList **find_list(GDListStore *s, GLuint id) {
  GDList **p = &s->lists;
  while (*p && (*p)->name != id)
    p = &(*p)->next;
  return p;
}
static void release_list(GDList *l) {
  if (!--l->refs)
    gd_lists_discard(l);
}
static bool gd_list_uses_extra(unsigned opcode) {
  switch (opcode) {
  case GD_LIST_glMaterialfv:
  case GD_LIST_glLoadMatrixf:
  case GD_LIST_glMultMatrixf:
  case GD_LIST_glTexGendv:
  case GD_LIST_glTexEnvfv:
  case GD_LIST_glFogfv:
  case GD_LIST_glLightfv:
  case GD_LIST_glLightModelfv:
    return true;
  default:
    return false;
  }
}
bool gd_list_record(unsigned opcode, const double *values, unsigned count) {
  GLRenderer *r = currentRenderer;
  if (!r || !r->compilingList || r->listReplayDepth)
    return false;
  GDList *l = r->compilingList;
  if (opcode == GD_LIST_glBegin) {
    if (r->listPrimitive) {
      gd_api_error(GL_INVALID_OPERATION);
      return true;
    }
    if (values[0] > GL_POLYGON) {
      gd_api_error(GL_INVALID_ENUM);
      return true;
    }
    r->listPrimitive = true;
  } else if (opcode == GD_LIST_glEnd) {
    if (!r->listPrimitive) {
      gd_api_error(GL_INVALID_OPERATION);
      return true;
    }
    r->listPrimitive = false;
  }
  if (l->count == l->capacity) {
    size_t capacity = l->capacity ? l->capacity * 2 : 64;
    if (capacity > SIZE_MAX / sizeof(*l->commands)) {
      gd_api_error(GL_OUT_OF_MEMORY);
      return true;
    }
    void *commands = realloc(l->commands, capacity * sizeof(*l->commands));
    if (!commands) {
      gd_api_error(GL_OUT_OF_MEMORY);
      return true;
    }
    l->commands = commands;
    l->capacity = capacity;
  }
  GDListCommand *c = &l->commands[l->count];
  c->opcode = (uint16_t)opcode;
  c->count = (uint16_t)count;
  c->extra = 0;
  if (gd_list_uses_extra(opcode)) {
    if (l->extraCount + count > l->extraCapacity) {
      size_t cap = l->extraCapacity ? l->extraCapacity * 2 : 64;
      while (cap < l->extraCount + count)
        cap *= 2;
      if (cap > SIZE_MAX / sizeof(*l->extras) || l->extraCount > UINT32_MAX) {
        gd_api_error(GL_OUT_OF_MEMORY);
        return true;
      }
      double *extras = realloc(l->extras, cap * sizeof(*l->extras));
      if (!extras) {
        gd_api_error(GL_OUT_OF_MEMORY);
        return true;
      }
      l->extras = extras;
      l->extraCapacity = cap;
    }
    c->extra = (uint32_t)l->extraCount;
    memcpy(l->extras + l->extraCount, values, count * sizeof(*values));
    l->extraCount += count;
  } else {
    c->v.u[0] = c->v.u[1] = c->v.u[2] = c->v.u[3] = 0;
    switch (opcode) {
    case GD_LIST_glBegin:
    case GD_LIST_glShadeModel:
    case GD_LIST_glMatrixMode:
    case GD_LIST_glEnable:
    case GD_LIST_glDisable:
    case GD_LIST_CALL:
    case GD_LIST_BASE:
    case GD_LIST_RELATIVE_CALL:
    case GD_LIST_glDepthMask:
      c->v.u[0] = (uint32_t)values[0];
      break;
    case GD_LIST_glBindTexture:
    case GD_LIST_glBlendFunc:
    case GD_LIST_glColorMaterial:
      c->v.u[0] = (uint32_t)values[0];
      c->v.u[1] = (uint32_t)values[1];
      break;
    case GD_LIST_glAlphaFunc:
      c->v.u[0] = (uint32_t)values[0];
      c->v.f[1] = (float)values[1];
      break;
    default:
      for (unsigned j = 0; j < count && j < 4; j++)
        c->v.f[j] = (float)values[j];
      break;
    }
  }
  ++l->count;
  return !r->listExecute;
}
API(GLuint, glGenLists, (GLsizei range)) {
  if (!gd_api_state_change())
    return 0;
  if (range < 0) {
    gd_api_error(GL_INVALID_VALUE);
    return 0;
  }
  if (!range)
    return 0;
  GDListStore *s = currentRenderer->listStore;
  pthread_mutex_lock(&s->mutex);
  GLuint id = 0;
  if ((GLuint)range <= UINT_MAX - s->highest) {
    id = s->highest + 1;
    s->highest += range;
  }
  pthread_mutex_unlock(&s->mutex);
  return id;
}
API(void, glNewList, (GLuint name, GLenum mode)) {
  if (!gd_api_state_change())
    return;
  GLRenderer *r = currentRenderer;
  if (!name) {
    gd_api_error(GL_INVALID_VALUE);
    return;
  }
  if (mode != 0x1300 && mode != 0x1301) {
    gd_api_error(GL_INVALID_ENUM);
    return;
  }
  if (r->compilingList) {
    gd_api_error(GL_INVALID_OPERATION);
    return;
  }
  GDList *l = calloc(1, sizeof(*l));
  if (!l) {
    gd_api_error(GL_OUT_OF_MEMORY);
    return;
  }
  l->name = name;
  l->refs = 1;
  r->compilingList = l;
  r->listExecute = mode == 0x1301;
  r->listPrimitive = false;
}
API(void, glEndList, (void)) {
  GLRenderer *r = currentRenderer;
  if (!r)
    return;
  if (!r->compilingList || r->listPrimitive) {
    gd_api_error(GL_INVALID_OPERATION);
    return;
  }
  GLRenderer_drawImmediate(r);
  GDListStore *s = r->listStore;
  pthread_mutex_lock(&s->mutex);
  GDList *l = r->compilingList;
  GDList **p = find_list(s, l->name);
  GDList *old = *p;
  l->next = old ? old->next : NULL;
  *p = l;
  if (l->name > s->highest)
    s->highest = l->name;
  if (old)
    release_list(old);
  pthread_mutex_unlock(&s->mutex);
  r->compilingList = NULL;
}
API(GLboolean, glIsList, (GLuint name)) {
  if (!gd_api_ready())
    return false;
  GDListStore *s = currentRenderer->listStore;
  pthread_mutex_lock(&s->mutex);
  bool found = *find_list(s, name) != NULL;
  pthread_mutex_unlock(&s->mutex);
  return found;
}
API(void, glDeleteLists, (GLuint name, GLsizei range)) {
  if (!gd_api_state_change())
    return;
  if (range < 0) {
    gd_api_error(GL_INVALID_VALUE);
    return;
  }
  GDListStore *s = currentRenderer->listStore;
  pthread_mutex_lock(&s->mutex);
  GDList **p = &s->lists;
  while (*p) {
    GDList *l = *p;
    if (l->name >= name && (uint64_t)l->name - name < (unsigned)range) {
      *p = l->next;
      release_list(l);
    } else
      p = &l->next;
  }
  pthread_mutex_unlock(&s->mutex);
}
extern void replay_glBegin(GLenum mode) __asm__("glBegin");
extern void replay_glEnd(void) __asm__("glEnd");
extern void replay_glVertex4f(GLfloat x, GLfloat y, GLfloat z,
                              GLfloat w) __asm__("glVertex4f");
extern void replay_glColor4f(GLfloat r, GLfloat g, GLfloat b,
                             GLfloat a) __asm__("glColor4f");
extern void replay_glNormal3f(GLfloat x, GLfloat y,
                              GLfloat z) __asm__("glNormal3f");
extern void replay_glTexCoord2f(GLfloat s, GLfloat t) __asm__("glTexCoord2f");
extern void replay_glMaterialfv(GLenum face, GLenum pname,
                                const GLfloat *p) __asm__("glMaterialfv");
extern void replay_glShadeModel(GLenum mode) __asm__("glShadeModel");
extern void replay_glMatrixMode(GLenum mode) __asm__("glMatrixMode");
extern void replay_glLoadIdentity(void) __asm__("glLoadIdentity");
extern void
replay_glLoadMatrixf(const GLfloat *matrix) __asm__("glLoadMatrixf");
extern void
replay_glMultMatrixf(const GLfloat *matrix) __asm__("glMultMatrixf");
extern void replay_glPushMatrix(void) __asm__("glPushMatrix");
extern void replay_glPopMatrix(void) __asm__("glPopMatrix");
extern void replay_glTranslatef(GLfloat x, GLfloat y,
                                GLfloat z) __asm__("glTranslatef");
extern void replay_glScalef(GLfloat x, GLfloat y,
                            GLfloat z) __asm__("glScalef");
extern void replay_glRotatef(GLfloat angle, GLfloat x, GLfloat y,
                             GLfloat z) __asm__("glRotatef");
extern void replay_glTexGendv(GLenum,GLenum,const GLdouble*) __asm__("glTexGendv");
extern void replay_glEnable(GLenum cap) __asm__("glEnable");
extern void replay_glDisable(GLenum cap) __asm__("glDisable");
extern void replay_glBindTexture(GLenum target, GLuint id) __asm__("glBindTexture");
extern void replay_glAlphaFunc(GLenum func, GLclampf ref) __asm__("glAlphaFunc");
extern void replay_glBlendFunc(GLenum src, GLenum dst) __asm__("glBlendFunc");
extern void replay_glDepthMask(GLboolean value) __asm__("glDepthMask");
extern void replay_glTexEnvfv(GLenum target, GLenum pname, const GLfloat *p) __asm__("glTexEnvfv");
extern void replay_glFogfv(GLenum pname, const GLfloat *p) __asm__("glFogfv");
extern void replay_glLightfv(GLenum light, GLenum pname, const GLfloat *p) __asm__("glLightfv");
extern void replay_glLightModelfv(GLenum pname, const GLfloat *p) __asm__("glLightModelfv");
extern void replay_glColorMaterial(GLenum face, GLenum mode) __asm__("glColorMaterial");
API(void, glCallList, (GLuint name)) {
  if (!gd_api_ready())
    return;
  if (gd_list_record(GD_LIST_CALL, (double[]){name}, 1))
    return;
  GLRenderer *r = currentRenderer;
  if (r->listReplayDepth >= 64) {
    gd_api_error(GL_STACK_OVERFLOW);
    return;
  }
  GDListStore *store = r->listStore;
  pthread_mutex_lock(&store->mutex);
  GDList *list = *find_list(store, name);
  if (list)
    ++list->refs;
  pthread_mutex_unlock(&store->mutex);
  if (!list)
    return;
  ++r->listReplayDepth;
  for (size_t i = 0; i < list->count; i++) {
    GDListCommand *c = &list->commands[i];
    const float *f = c->v.f;
    const uint32_t *u = c->v.u;
    const double *v = list->extras ? list->extras + c->extra : NULL;
    GLfloat floats[16];
    switch (c->opcode) {
    case GD_LIST_glBegin:
      if (r->activeMesh) {
        gd_api_error(GL_INVALID_OPERATION);
      } else if (u[0] > GL_POLYGON) {
        gd_api_error(GL_INVALID_ENUM);
      } else if (r->clipHeight && (u[0] == GL_POINTS ||
                 (r->clientState.program && r->clientState.program->directUnsafe) ||
                 ARBProgram_isActive(GL_VERTEX_PROGRAM_ARB) ||
                 ARBProgram_isActive(GL_FRAGMENT_PROGRAM_ARB)) &&
                 !gd_glx_require_unflipped("immediate-coordinates")) {
        break;
      } else {
        GLRenderer_beginImmediate(r, u[0]);
      }
      break;
    case GD_LIST_glEnd:
      if (!r->activeMesh)
        gd_api_error(GL_INVALID_OPERATION);
      else
        GLRenderer_endImmediate(r);
      break;
    case GD_LIST_glVertex4f:
      if (r->activeMesh)
        GLRenderer_addVertex(r, f[0], f[1], f[2], f[3]);
      else
        gd_api_error(GL_INVALID_OPERATION);
      break;
    case GD_LIST_glColor4f:
      GLRenderer_setCurrentAttrib(r, COLOR_ARRAY_INDEX, f);
      if (r->state.colorMaterial.enabled)
        GLRenderer_setMaterialParams(r, r->state.colorMaterial.face,
                                     r->state.colorMaterial.mode, (void *)f);
      break;
    case GD_LIST_glNormal3f:
      GLRenderer_setCurrentAttrib(r, NORMAL_ARRAY_INDEX, f);
      break;
    case GD_LIST_glTexCoord2f: {
      const float tc[4] = {f[0], f[1], 0.0f, 1.0f};
      GLRenderer_setCurrentAttrib(r, TEXCOORD_ARRAY_INDEX, tc);
      break;
    }
    case GD_LIST_glMaterialfv:
      for (unsigned j = 0; j < 4; j++)
        floats[j] = (GLfloat)v[j + 2];
      replay_glMaterialfv((GLenum)v[0], (GLenum)v[1], floats);
      break;
    case GD_LIST_glShadeModel:
      replay_glShadeModel(u[0]);
      break;
    case GD_LIST_glMatrixMode:
      replay_glMatrixMode(u[0]);
      break;
    case GD_LIST_glLoadIdentity:
      if (!r->activeMesh && (r->matrixIndex == MODEL_VIEW_MATRIX_INDEX &&
          (ArrayDeque_isEmpty(&r->meshes) || r->batchPreTransformed)))
        mat4_identity(GLRenderer_getCurrentMatrix(r));
      else
        replay_glLoadIdentity();
      break;
    case GD_LIST_glLoadMatrixf:
      for (unsigned j = 0; j < 16; j++)
        floats[j] = (GLfloat)v[j];
      replay_glLoadMatrixf(floats);
      break;
    case GD_LIST_glMultMatrixf:
      for (unsigned j = 0; j < 16; j++)
        floats[j] = (GLfloat)v[j];
      replay_glMultMatrixf(floats);
      break;
    case GD_LIST_glPushMatrix:
      if (r->activeMesh)
        gd_api_error(GL_INVALID_OPERATION);
      else
        GLRenderer_pushMatrix(r);
      break;
    case GD_LIST_glPopMatrix:
      if (!r->activeMesh && (r->matrixIndex == MODEL_VIEW_MATRIX_INDEX &&
          (ArrayDeque_isEmpty(&r->meshes) || r->batchPreTransformed)))
        GLRenderer_popMatrix(r);
      else
        replay_glPopMatrix();
      break;
    case GD_LIST_glTranslatef:
      if (!r->activeMesh && (r->matrixIndex == MODEL_VIEW_MATRIX_INDEX &&
          (ArrayDeque_isEmpty(&r->meshes) || r->batchPreTransformed))) {
        float *m = GLRenderer_getCurrentMatrix(r);
        mat4_translate(m, m, f[0], f[1], f[2]);
      } else {
        replay_glTranslatef(f[0], f[1], f[2]);
      }
      break;
    case GD_LIST_glScalef:
      if (!r->activeMesh && (r->matrixIndex == MODEL_VIEW_MATRIX_INDEX &&
          (ArrayDeque_isEmpty(&r->meshes) || r->batchPreTransformed))) {
        float *m = GLRenderer_getCurrentMatrix(r);
        mat4_scale(m, m, f[0], f[1], f[2]);
      } else {
        replay_glScalef(f[0], f[1], f[2]);
      }
      break;
    case GD_LIST_glRotatef:
      if (!r->activeMesh && (r->matrixIndex == MODEL_VIEW_MATRIX_INDEX &&
          (ArrayDeque_isEmpty(&r->meshes) || r->batchPreTransformed))) {
        float *m = GLRenderer_getCurrentMatrix(r);
        mat4_rotate(m, m, f[0] * (3.14159265358979323846f / 180.f), f[1], f[2], f[3]);
      } else {
        replay_glRotatef(f[0], f[1], f[2], f[3]);
      }
      break;
    case GD_LIST_glEnable:
      replay_glEnable(u[0]);
      break;
    case GD_LIST_glDisable:
      replay_glDisable(u[0]);
      break;
    case GD_LIST_glTexGendv:
      replay_glTexGendv((GLenum)v[0], (GLenum)v[1], v + 2);
      break;
    case GD_LIST_glBindTexture:
      replay_glBindTexture((GLenum)u[0], (GLuint)u[1]);
      break;
    case GD_LIST_glAlphaFunc:
      replay_glAlphaFunc((GLenum)u[0], (GLclampf)f[1]);
      break;
    case GD_LIST_glBlendFunc:
      replay_glBlendFunc((GLenum)u[0], (GLenum)u[1]);
      break;
    case GD_LIST_glDepthMask:
      replay_glDepthMask((GLboolean)(u[0] != 0));
      break;
    case GD_LIST_glTexEnvfv:
      for (unsigned j = 0; j < 4; j++) floats[j] = (GLfloat)v[j + 2];
      replay_glTexEnvfv((GLenum)v[0], (GLenum)v[1], floats);
      break;
    case GD_LIST_glFogfv:
      for (unsigned j = 0; j < 4; j++) floats[j] = (GLfloat)v[j + 1];
      replay_glFogfv((GLenum)v[0], floats);
      break;
    case GD_LIST_glLightfv:
      for (unsigned j = 0; j < 4; j++) floats[j] = (GLfloat)v[j + 2];
      replay_glLightfv((GLenum)v[0], (GLenum)v[1], floats);
      break;
    case GD_LIST_glLightModelfv:
      for (unsigned j = 0; j < 4; j++) floats[j] = (GLfloat)v[j + 1];
      replay_glLightModelfv((GLenum)v[0], floats);
      break;
    case GD_LIST_glColorMaterial:
      replay_glColorMaterial((GLenum)u[0], (GLenum)u[1]);
      break;
    case GD_LIST_BASE:
      r->listBase = (GLuint)u[0];
      break;
    case GD_LIST_RELATIVE_CALL:
      api_glCallList(r->listBase + (GLuint)u[0]);
      break;
    case GD_LIST_CALL:
      api_glCallList((GLuint)u[0]);
      break;
    }
  }
  --r->listReplayDepth;
  pthread_mutex_lock(&store->mutex);
  release_list(list);
  pthread_mutex_unlock(&store->mutex);
}

API(void, glListBase, (GLuint base)) {
  if (!gd_api_state_change())
    return;
  if (gd_list_record(GD_LIST_BASE, (double[]){base}, 1))
    return;
  currentRenderer->listBase = base;
}
API(void, glCallLists, (GLsizei n, GLenum type, const void *lists)) {
  if (!gd_api_ready())
    return;
  if (n < 0) {
    gd_api_error(GL_INVALID_VALUE);
    return;
  }
  unsigned bytes;
  switch (type) {
  case GL_BYTE:
  case GL_UNSIGNED_BYTE:
    bytes = 1;
    break;
  case GL_SHORT:
  case GL_UNSIGNED_SHORT:
  case 0x1407:
    bytes = 2;
    break;
  case 0x1408:
    bytes = 3;
    break;
  case GL_INT:
  case GL_UNSIGNED_INT:
  case GL_FLOAT:
  case 0x1409:
    bytes = 4;
    break;
  default:
    gd_api_error(GL_INVALID_ENUM);
    return;
  }
  const unsigned char *data = lists;
  for (GLsizei i = 0; i < n; i++, data += bytes) {
    GLuint index = 0;
    if (type >= 0x1407 && type <= 0x1409) {
      for (unsigned j = 0; j < bytes; j++)
        index = (index << 8) | data[j];
    } else {
      switch (type) {
      case GL_BYTE: {
        GLbyte v;
        memcpy(&v, data, 1);
        index = v;
        break;
      }
      case GL_UNSIGNED_BYTE:
        index = *data;
        break;
      case GL_SHORT: {
        GLshort v;
        memcpy(&v, data, 2);
        index = v;
        break;
      }
      case GL_UNSIGNED_SHORT: {
        GLushort v;
        memcpy(&v, data, 2);
        index = v;
        break;
      }
      case GL_FLOAT: {
        GLfloat v;
        memcpy(&v, data, 4);
        index = (GLuint)(GLint)v;
        break;
      }
      default:
        memcpy(&index, data, 4);
        break;
      }
    }
    if (!gd_list_record(GD_LIST_RELATIVE_CALL, (double[]){index}, 1))
      api_glCallList(currentRenderer->listBase + index);
  }
}
