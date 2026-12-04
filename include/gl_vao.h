#ifndef GLADIO_GL_VAO_H
#define GLADIO_GL_VAO_H

#include "gladio.h"
#include "gl_buffer.h"

#define POSITION_ARRAY_INDEX 0
#define COLOR_ARRAY_INDEX 1
#define NORMAL_ARRAY_INDEX 2
#define SECONDARY_COLOR_ARRAY_INDEX 3
#define FOG_COORD_ARRAY_INDEX 4
#define TEXCOORD_ARRAY_INDEX 5
#define GENERIC_VERTEX_ARRAY_INDEX (TEXCOORD_ARRAY_INDEX + MAX_TEXTURES)

#define GL_GENERIC_VERTEX_ARRAY 0x9500

#define VERTEX_ATTRIB_DISABLED 0
#define VERTEX_ATTRIB_LEGACY_ENABLED 1
#define VERTEX_ATTRIB_ENABLED 2

typedef struct GLVertexAttrib {
#ifdef GL_SERVER
    bool normalized, integer;
    GLuint bindingIndex, relativeOffset;
    bool separateBinding;
    int type;
    GLuint boundArrayBuffer;
    int size;
#endif
    void* pointer;
    GLsizei stride, declaredStride;
    GLuint divisor;
    uint8_t state;
} GLVertexAttrib;

typedef struct GDVertexBinding {
    GLuint buffer, divisor;
    GLintptr offset;
    GLsizei stride;
} GDVertexBinding;

typedef struct GLVertexArrayObject {
    GLuint name;
    uint8_t maxEnabledAttribs;
    GLVertexAttrib attribs[VERTEX_ATTRIB_COUNT];
    GLBuffer* buffer[MAX_BUFFER_TARGETS];
    GLuint bgraBuffer;
    GDVertexBinding bindings[MAX_GENERIC_VERTEX_ATTRIBS];
} GLVertexArrayObject;

extern void gd_vertex_refresh_binding(GLVertexArrayObject* vao, GLuint binding);
extern void GLVertexArrayObject_setAttribState(GLClientState* clientState, GLuint index, uint8_t state, bool clear);
extern void GLVertexArrayObject_setBound(GLClientState* clientState, GLuint id);
extern void GLVertexArrayObject_delete(GLClientState* clientState, GLuint id);

#endif