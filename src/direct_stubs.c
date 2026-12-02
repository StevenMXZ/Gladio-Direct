/* Required Wine OpenGL 1.0/1.1 ABI; unsupported calls report errors. */
#include "direct_api.h"
#include "desktop_types.h"
API(void,glAccum,(GLenum op,GLfloat value)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glArrayElement,(GLint i)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glBitmap,(GLsizei width,GLsizei height,GLfloat xorig,GLfloat yorig,GLfloat xmove,GLfloat ymove,const GLubyte *bitmap)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glCallList,(GLuint list)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glCallLists,(GLsizei n,GLenum type,const void *lists)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glClearAccum,(GLfloat red,GLfloat green,GLfloat blue,GLfloat alpha)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glClearIndex,(GLfloat c)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glClipPlane,(GLenum plane,const GLdouble *equation)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glCopyPixels,(GLint x,GLint y,GLsizei width,GLsizei height,GLenum type)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glDeleteLists,(GLuint list,GLsizei range)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glEdgeFlag,(GLboolean flag)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glEdgeFlagPointer,(GLsizei stride,const void *pointer)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glEdgeFlagv,(const GLboolean *flag)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glEndList,(void)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glEvalCoord1d,(GLdouble u)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glEvalCoord1dv,(const GLdouble *u)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glEvalCoord1f,(GLfloat u)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glEvalCoord1fv,(const GLfloat *u)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glEvalCoord2d,(GLdouble u,GLdouble v)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glEvalCoord2dv,(const GLdouble *u)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glEvalCoord2f,(GLfloat u,GLfloat v)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glEvalCoord2fv,(const GLfloat *u)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glEvalMesh1,(GLenum mode,GLint i1,GLint i2)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glEvalMesh2,(GLenum mode,GLint i1,GLint i2,GLint j1,GLint j2)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glEvalPoint1,(GLint i)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glEvalPoint2,(GLint i,GLint j)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glFeedbackBuffer,(GLsizei size,GLenum type,GLfloat *buffer)){gd_api_error(GL_INVALID_OPERATION);}
API(GLuint,glGenLists,(GLsizei range)){gd_api_error(GL_INVALID_OPERATION);return 0;}
API(void,glGetClipPlane,(GLenum plane,GLdouble *equation)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glGetLightfv,(GLenum light,GLenum pname,GLfloat *params)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glGetLightiv,(GLenum light,GLenum pname,GLint *params)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glGetMapdv,(GLenum target,GLenum query,GLdouble *v)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glGetMapfv,(GLenum target,GLenum query,GLfloat *v)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glGetMapiv,(GLenum target,GLenum query,GLint *v)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glGetMaterialfv,(GLenum face,GLenum pname,GLfloat *params)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glGetMaterialiv,(GLenum face,GLenum pname,GLint *params)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glGetPixelMapfv,(GLenum map,GLfloat *values)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glGetPixelMapuiv,(GLenum map,GLuint *values)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glGetPixelMapusv,(GLenum map,GLushort *values)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glGetPolygonStipple,(GLubyte *mask)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glGetTexEnvfv,(GLenum target,GLenum pname,GLfloat *params)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glGetTexEnviv,(GLenum target,GLenum pname,GLint *params)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glGetTexGendv,(GLenum coord,GLenum pname,GLdouble *params)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glGetTexGenfv,(GLenum coord,GLenum pname,GLfloat *params)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glGetTexGeniv,(GLenum coord,GLenum pname,GLint *params)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glIndexMask,(GLuint mask)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glIndexPointer,(GLenum type,GLsizei stride,const void *pointer)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glIndexd,(GLdouble c)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glIndexdv,(const GLdouble *c)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glIndexf,(GLfloat c)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glIndexfv,(const GLfloat *c)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glIndexi,(GLint c)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glIndexiv,(const GLint *c)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glIndexs,(GLshort c)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glIndexsv,(const GLshort *c)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glIndexub,(GLubyte c)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glIndexubv,(const GLubyte *c)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glInitNames,(void)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glInterleavedArrays,(GLenum format,GLsizei stride,const void *pointer)){gd_api_error(GL_INVALID_OPERATION);}
API(GLboolean,glIsList,(GLuint list)){gd_api_error(GL_INVALID_OPERATION);return 0;}
API(void,glLineStipple,(GLint factor,GLushort pattern)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glListBase,(GLuint base)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glLoadName,(GLuint name)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glLogicOp,(GLenum opcode)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glMap1d,(GLenum target,GLdouble u1,GLdouble u2,GLint stride,GLint order,const GLdouble *points)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glMap1f,(GLenum target,GLfloat u1,GLfloat u2,GLint stride,GLint order,const GLfloat *points)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glMap2d,(GLenum target,GLdouble u1,GLdouble u2,GLint ustride,GLint uorder,GLdouble v1,GLdouble v2,GLint vstride,GLint vorder,const GLdouble *points)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glMap2f,(GLenum target,GLfloat u1,GLfloat u2,GLint ustride,GLint uorder,GLfloat v1,GLfloat v2,GLint vstride,GLint vorder,const GLfloat *points)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glMapGrid1d,(GLint un,GLdouble u1,GLdouble u2)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glMapGrid1f,(GLint un,GLfloat u1,GLfloat u2)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glMapGrid2d,(GLint un,GLdouble u1,GLdouble u2,GLint vn,GLdouble v1,GLdouble v2)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glMapGrid2f,(GLint un,GLfloat u1,GLfloat u2,GLint vn,GLfloat v1,GLfloat v2)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glNewList,(GLuint list,GLenum mode)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glPassThrough,(GLfloat token)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glPixelMapfv,(GLenum map,GLsizei mapsize,const GLfloat *values)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glPixelMapuiv,(GLenum map,GLsizei mapsize,const GLuint *values)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glPixelMapusv,(GLenum map,GLsizei mapsize,const GLushort *values)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glPixelTransferf,(GLenum pname,GLfloat param)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glPixelTransferi,(GLenum pname,GLint param)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glPolygonStipple,(const GLubyte *mask)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glPopClientAttrib,(void)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glPopName,(void)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glPushClientAttrib,(GLbitfield mask)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glPushName,(GLuint name)){gd_api_error(GL_INVALID_OPERATION);}
API(GLint,glRenderMode,(GLenum mode)){gd_api_error(GL_INVALID_OPERATION);return 0;}
API(void,glSelectBuffer,(GLsizei size,GLuint *buffer)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glTexGend,(GLenum coord,GLenum pname,GLdouble param)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glTexGendv,(GLenum coord,GLenum pname,const GLdouble *params)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glTexGenf,(GLenum coord,GLenum pname,GLfloat param)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glTexGenfv,(GLenum coord,GLenum pname,const GLfloat *params)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glTexGeni,(GLenum coord,GLenum pname,GLint param)){gd_api_error(GL_INVALID_OPERATION);}
API(void,glTexGeniv,(GLenum coord,GLenum pname,const GLint *params)){gd_api_error(GL_INVALID_OPERATION);}
