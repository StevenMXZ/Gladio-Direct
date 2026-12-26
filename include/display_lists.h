#ifndef GD_DISPLAY_LISTS_H
#define GD_DISPLAY_LISTS_H
#include "gladio.h"
typedef struct GDListStore GDListStore;
enum {
  GD_LIST_glBegin,
  GD_LIST_glEnd,
  GD_LIST_glVertex4f,
  GD_LIST_glColor4f,
  GD_LIST_glNormal3f,
  GD_LIST_glTexCoord2f,
  GD_LIST_glMaterialfv,
  GD_LIST_glShadeModel,
  GD_LIST_glMatrixMode,
  GD_LIST_glLoadIdentity,
  GD_LIST_glLoadMatrixf,
  GD_LIST_glMultMatrixf,
  GD_LIST_glPushMatrix,
  GD_LIST_glPopMatrix,
  GD_LIST_glTranslatef,
  GD_LIST_glScalef,
  GD_LIST_glRotatef,
  GD_LIST_glEnable,
  GD_LIST_glDisable,
  GD_LIST_CALL,
  GD_LIST_BASE,
  GD_LIST_glTexGendv,
  GD_LIST_RELATIVE_CALL,
  GD_LIST_glBindTexture,
  GD_LIST_glAlphaFunc,
  GD_LIST_glBlendFunc,
  GD_LIST_glDepthMask,
  GD_LIST_glTexEnvfv,
  GD_LIST_glFogfv,
  GD_LIST_glLightfv,
  GD_LIST_glLightModelfv,
  GD_LIST_glColorMaterial
};
GDListStore *gd_lists_create(void);
void gd_lists_destroy(GDListStore *);
void gd_lists_discard(void *);
bool gd_list_record(unsigned, const double *, unsigned);
#define GD_LIST_RECORD(op, ...) \
  (currentRenderer && currentRenderer->compilingList && \
   !currentRenderer->listReplayDepth && gd_list_record((op), __VA_ARGS__))
#endif
