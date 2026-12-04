#ifndef GLADIO_H
#define GLADIO_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include <limits.h>
#include <unistd.h>
#include <pthread.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl32.h>
#include <GLES2/gl2ext.h>
#include "gles_dispatch.h"
#include "winlator.h"
#define GL_SERVER 1
#define DEBUG_MODE 0
#define IS_DEBUG_ENABLED(type) 0
#define PIXEL_READ_CACHE_SKIP_FRAMES 0
#define SKIP_GL_FINISH 0
#define GL_STRING_VERSION "3.3"
#define GL_STRING_RENDERER "Gladio"
#define GL_STRING_SHADING_LANGUAGE_VERSION "3.30"
#define MAX_LIGHTS 4
#define MAX_TEXTURES 8
/* Programmable sampler bindings are independent of fixed-function coordinates. */
#define MAX_TEXTURE_BINDINGS 192
#define MAX_TEXTURE_TARGETS 8
#define MAX_FRAMEBUFFER_TARGETS 3
#define MAX_BUFFER_TARGETS 13
#define MAX_ARB_PROGRAM_TARGETS 2
#define MAX_FB_COLOR_ATTACHMENTS 8
#define MIN_VERTEX_ATTRIBS 5
#define MAX_GENERIC_VERTEX_ATTRIBS 16
#define VERTEX_ATTRIB_COUNT (MIN_VERTEX_ATTRIBS + MAX_TEXTURES + MAX_GENERIC_VERTEX_ATTRIBS)


typedef struct GLClientState GLClientState;
typedef struct GLRenderer GLRenderer;
typedef struct ShaderMaterial ShaderMaterial;
#include "arrays.h"
#include "image_utils.h"
#include "texture_utils.h"
#include "time_utils.h"
#include "string_utils.h"
static inline int getGLCallParamsCount(GLenum pname, bool* isColor) {
    if (isColor) *isColor = false;
    switch (pname) {
        case GL_PATCH_DEFAULT_INNER_LEVEL:
            return 2;
        case GL_SPOT_DIRECTION:
        case GL_POINT_DISTANCE_ATTENUATION:
            return 3;
        case GL_POSITION:
        case GL_PATCH_DEFAULT_OUTER_LEVEL:
        case GL_TEXTURE_SWIZZLE_RGBA:
            return 4;
        case GL_AMBIENT:
        case GL_DIFFUSE:
        case GL_SPECULAR:
        case GL_EMISSION:
        case GL_AMBIENT_AND_DIFFUSE:
        case GL_TEXTURE_ENV_COLOR:
        case GL_FOG_COLOR:
        case GL_TEXTURE_BORDER_COLOR:
            if (isColor) *isColor = true;
            return 4;
        default:
            return 1;
    }
}

#define PARSE_PARAMSFV(pname, params) \
    bool isColor; \
    int paramCount = getGLCallParamsCount(pname, &isColor); \
    GLfloat paramsf[paramCount]; \
    for (int p = 0; p < paramCount; p++) paramsf[p] = (isColor ? (GLfloat)params[p] / (double)INT32_MAX : (GLfloat)params[p])

#define PARSE_PARAMSIFV(pname, params) \
    int paramCount = getGLCallParamsCount(pname, NULL); \
    GLfloat paramsf[paramCount]; \
    for (int p = 0; p < paramCount; p++) paramsf[p] = ((GLfloat)params[p])

#define PARSE_MATRIXF(md) \
    GLfloat mf[16]; \
    for (int p = 0; p < 16; p++) (mf[p] = (GLfloat)md[p])

static inline int sizeofGLType(GLenum type) {
    switch (type) {
        case GL_BYTE:
        case GL_UNSIGNED_BYTE:
            return sizeof(GLbyte);
        case GL_SHORT:
        case GL_UNSIGNED_SHORT:
            return sizeof(GLshort);
        case GL_INT:
        case GL_UNSIGNED_INT:
            return sizeof(GLint);
        case GL_HALF_FLOAT:
            return sizeof(GLhalf);
        case GL_FLOAT:
            return sizeof(GLfloat);
        case GL_DOUBLE:
            return sizeof(GLdouble);
        default:
            return 0;
    }
}

static inline uint8_t indexOfGLTarget(GLenum target) {
    switch (target) {
        case GL_TEXTURE_2D:
        case GL_FRAMEBUFFER:
        case GL_VERTEX_PROGRAM_ARB:
        case GL_VERTEX_PROGRAM_TWO_SIDE:
        case GL_ARRAY_BUFFER:
        case GL_TEXTURE_1D:
        case GL_TEXTURE_RECTANGLE:
            return 0;
        case GL_TEXTURE_3D:
        case GL_DRAW_FRAMEBUFFER:
        case GL_FRAGMENT_PROGRAM_ARB:
        case GL_ELEMENT_ARRAY_BUFFER:
            return 1;
        case GL_TEXTURE_CUBE_MAP:
        case GL_READ_FRAMEBUFFER:
        case GL_PIXEL_PACK_BUFFER:
            return 2;
        case GL_PIXEL_UNPACK_BUFFER:
        case GL_TEXTURE_2D_ARRAY:
        case GL_TEXTURE_1D_ARRAY:
            return 3;
        case GL_UNIFORM_BUFFER:
            return 4;
        case GL_TEXTURE_2D_MULTISAMPLE: return 4;
        case GL_TEXTURE_BUFFER: return 5;
        case GL_TEXTURE_2D_MULTISAMPLE_ARRAY: return 6;
        case GL_TEXTURE_CUBE_MAP_ARRAY: return 7;
        case GL_COPY_READ_BUFFER: return 6;
        case GL_COPY_WRITE_BUFFER: return 7;
        case GL_TRANSFORM_FEEDBACK_BUFFER: return 8;
        case GL_SHADER_STORAGE_BUFFER: return 9;
        case GL_DRAW_INDIRECT_BUFFER: return 10;
        case GL_DISPATCH_INDIRECT_BUFFER: return 11;
        case GL_ATOMIC_COUNTER_BUFFER: return 12;
        default:
            if (target >= GL_TEXTURE_CUBE_MAP_POSITIVE_X && target <= GL_TEXTURE_CUBE_MAP_NEGATIVE_Z) return 2;
            println("gladio: unimplemented gl target %x", target);
            return -1;
    }
}

#endif