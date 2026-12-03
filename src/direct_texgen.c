#include "direct_api.h"
#include "display_lists.h"

static GLTexGen *texgen(GLenum coord, GLenum pname, unsigned *component) {
  if (!gd_api_state_change())
    return NULL;
  if (coord < GL_S || coord > GL_Q ||
      (pname != GL_TEXTURE_GEN_MODE && pname != GL_OBJECT_PLANE &&
       pname != GL_EYE_PLANE)) {
    gd_api_error(GL_INVALID_ENUM);
    return NULL;
  }
  *component = coord - GL_S;
  return &currentRenderer->state
              .texGen[currentRenderer->clientState.activeTexture];
}
static void set_gen(GLenum coord, GLenum pname, const double *p) {
  if (coord < GL_S || coord > GL_Q ||
      (pname != GL_TEXTURE_GEN_MODE && pname != GL_OBJECT_PLANE &&
       pname != GL_EYE_PLANE)) {
    gd_api_error(GL_INVALID_ENUM);
    return;
  }
  if (pname == GL_TEXTURE_GEN_MODE) {
    double m = p[0];
    unsigned component = coord - GL_S;
    if ((m != GL_OBJECT_LINEAR && m != GL_EYE_LINEAR && m != GL_SPHERE_MAP &&
         m != GL_NORMAL_MAP && m != GL_REFLECTION_MAP) ||
        (m == GL_SPHERE_MAP && component > 1) ||
        ((m == GL_NORMAL_MAP || m == GL_REFLECTION_MAP) && component == 3)) {
      gd_api_error(GL_INVALID_ENUM);
      return;
    }
  }
  unsigned count = pname == GL_TEXTURE_GEN_MODE ? 1 : 4;
  double values[6] = {coord, pname};
  for (unsigned i = 0; i < count; i++)
    values[2 + i] = p[i];
  if (gd_list_record(GD_LIST_glTexGendv, values, count + 2))
    return;
  unsigned c;
  GLTexGen *gen = texgen(coord, pname, &c);
  if (!gen)
    return;
  if (pname == GL_TEXTURE_GEN_MODE) {
    gen->mode[c] = (GLint)p[0];
  } else if (pname == GL_OBJECT_PLANE) {
    for (unsigned j = 0; j < 4; j++)
      gen->objectPlane[c * 4 + j] = (float)p[j];
  } else {
    float inverse[16];
    mat4_inverse(inverse, GLRenderer_getMatrixFromStack(
                              currentRenderer, MODEL_VIEW_MATRIX_INDEX));
    for (unsigned j = 0; j < 4; j++) {
      double value = 0;
      for (unsigned k = 0; k < 4; k++)
        value += inverse[j * 4 + k] * p[k];
      gen->eyePlane[c * 4 + j] = (float)value;
    }
  }
}
static bool get_gen(GLenum coord, GLenum pname, double *p) {
  unsigned c;
  GLTexGen *gen = texgen(coord, pname, &c);
  if (!gen)
    return false;
  if (pname == GL_TEXTURE_GEN_MODE)
    p[0] = gen->mode[c];
  else
    for (unsigned j = 0; j < 4; j++)
      p[j] = (pname == GL_OBJECT_PLANE ? gen->objectPlane
                                       : gen->eyePlane)[c * 4 + j];
  return true;
}
API(void, glTexGendv, (GLenum c, GLenum n, const GLdouble *p)) {
  set_gen(c, n, p);
}
API(void, glTexGenfv, (GLenum c, GLenum n, const GLfloat *p)) {
  if (n != GL_TEXTURE_GEN_MODE && n != GL_OBJECT_PLANE && n != GL_EYE_PLANE) {
    gd_api_error(GL_INVALID_ENUM);
    return;
  }
  double v[4];
  unsigned size = n == GL_TEXTURE_GEN_MODE ? 1 : 4;
  for (unsigned j = 0; j < size; j++)
    v[j] = p[j];
  set_gen(c, n, v);
}
API(void, glTexGeniv, (GLenum c, GLenum n, const GLint *p)) {
  if (n != GL_TEXTURE_GEN_MODE && n != GL_OBJECT_PLANE && n != GL_EYE_PLANE) {
    gd_api_error(GL_INVALID_ENUM);
    return;
  }
  double v[4];
  unsigned size = n == GL_TEXTURE_GEN_MODE ? 1 : 4;
  for (unsigned j = 0; j < size; j++)
    v[j] = p[j];
  set_gen(c, n, v);
}
API(void, glTexGend, (GLenum c, GLenum n, GLdouble p)) {
  if (n != GL_TEXTURE_GEN_MODE) {
    gd_api_error(GL_INVALID_ENUM);
    return;
  }
  set_gen(c, n, &p);
}
API(void, glTexGenf, (GLenum c, GLenum n, GLfloat p)) {
  if (n != GL_TEXTURE_GEN_MODE) {
    gd_api_error(GL_INVALID_ENUM);
    return;
  }
  double v = p;
  set_gen(c, n, &v);
}
API(void, glTexGeni, (GLenum c, GLenum n, GLint p)) {
  if (n != GL_TEXTURE_GEN_MODE) {
    gd_api_error(GL_INVALID_ENUM);
    return;
  }
  double v = p;
  set_gen(c, n, &v);
}
API(void, glGetTexGendv, (GLenum c, GLenum n, GLdouble *p)) {
  get_gen(c, n, p);
}
API(void, glGetTexGenfv, (GLenum c, GLenum n, GLfloat *p)) {
  double v[4] = {0};
  if (!get_gen(c, n, v))
    return;
  for (unsigned j = 0; j < (n == GL_TEXTURE_GEN_MODE ? 1u : 4u); j++)
    p[j] = v[j];
}
API(void, glGetTexGeniv, (GLenum c, GLenum n, GLint *p)) {
  double v[4] = {0};
  if (!get_gen(c, n, v))
    return;
  for (unsigned j = 0; j < (n == GL_TEXTURE_GEN_MODE ? 1u : 4u); j++)
    p[j] = v[j];
}
