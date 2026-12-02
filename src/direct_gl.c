#include "gl_context.h"
#include "direct.h"

/* Different C identifiers keep GLES dispatch macros away from public symbols. */
#define API(ret, name, args) GD_PUBLIC ret api_##name args __asm__(#name); \
    GD_PUBLIC ret api_##name args
static void set_error(GLenum e) {
    if (currentRenderer && !currentRenderer->apiError) currentRenderer->apiError = e;
}
static int ready(void) { return currentRenderer != NULL; }
static int state_change(void) {
    if (!ready()) return 0;
    if (currentRenderer->activeMesh) { set_error(GL_INVALID_OPERATION); return 0; }
    GLRenderer_drawImmediate(currentRenderer); return 1;
}
API(GLenum, glGetError, (void)) {
    GLenum e = currentRenderer ? currentRenderer->apiError : GL_NO_ERROR;
    if (currentRenderer) currentRenderer->apiError = GL_NO_ERROR;
    return e ? e : ready() ? glGetError() : GL_NO_ERROR;
}
API(const GLubyte*, glGetString, (GLenum name)) {
    if (!ready()) return NULL;
    switch (name) {
        case GL_VENDOR: return (const GLubyte*)"Gladio";
        case GL_RENDERER: return (const GLubyte*)"Gladio Direct (experimental)";
        case GL_VERSION: return (const GLubyte*)"2.1 Gladio Direct (experimental)";
        case GL_SHADING_LANGUAGE_VERSION: return (const GLubyte*)"1.20";
        case GL_EXTENSIONS: return (const GLubyte*)"";
        default: set_error(GL_INVALID_ENUM); return NULL;
    }
}
API(void, glClearColor, (GLfloat r, GLfloat g, GLfloat b, GLfloat a)) {
    if (state_change()) glClearColor(r,g,b,a);
}
API(void, glClear, (GLbitfield mask)) { if (state_change()) glClear(mask); }
API(void, glViewport, (GLint x, GLint y, GLsizei w, GLsizei h)) { if (state_change()) glViewport(x,y,w,h); }
API(void, glScissor, (GLint x, GLint y, GLsizei w, GLsizei h)) { if (state_change()) glScissor(x,y,w,h); }
API(void, glColorMask, (GLboolean r, GLboolean g, GLboolean b, GLboolean a)) { if (state_change()) glColorMask(r,g,b,a); }
API(void, glDepthMask, (GLboolean value)) { if (state_change()) glDepthMask(value); }
API(void, glDepthFunc, (GLenum func)) { if (state_change()) glDepthFunc(func); }
API(void, glClearDepth, (double value)) { if (state_change()) glClearDepthf((GLfloat)value); }
API(void, glDepthRange, (double near, double far)) { if (state_change()) glDepthRangef((GLfloat)near, (GLfloat)far); }
API(void, glBlendFunc, (GLenum src, GLenum dst)) { if (state_change()) glBlendFunc(src,dst); }
API(void, glBlendEquation, (GLenum mode)) { if (state_change()) glBlendEquation(mode); }
API(void, glCullFace, (GLenum mode)) { if (state_change()) glCullFace(mode); }
API(void, glFrontFace, (GLenum mode)) { if (state_change()) glFrontFace(mode); }
API(void, glLineWidth, (GLfloat width)) { if (state_change()) glLineWidth(width); }
API(void, glPixelStorei, (GLenum pname, GLint param)) { if (state_change()) glPixelStorei(pname,param); }
API(void, glFinish, (void)) { if (state_change()) glFinish(); }
API(void, glFlush, (void)) { if (state_change()) glFlush(); }
API(void, glReadPixels, (GLint x, GLint y, GLsizei w, GLsizei h, GLenum format, GLenum type, void* pixels)) {
    if (!state_change()) return;
    /* Other pack formats and PBOs require a dedicated direct-path implementation. */
    if (format != GL_RGBA || type != GL_UNSIGNED_BYTE) { set_error(GL_INVALID_ENUM); return; }
    if (w < 0 || h < 0) { set_error(GL_INVALID_VALUE); return; }
    glReadPixels(x,y,w,h,format,type,pixels);
}
API(void, glEnable, (GLenum cap)) {
    if (state_change()) GLRenderer_setCapabilityState(currentRenderer, cap, true, -1);
}
API(void, glDisable, (GLenum cap)) {
    if (state_change()) GLRenderer_setCapabilityState(currentRenderer, cap, false, -1);
}
API(void, glBegin, (GLenum mode)) {
    if (!ready()) return;
    if (currentRenderer->activeMesh) { set_error(GL_INVALID_OPERATION); return; }
    if (mode > GL_POLYGON) { set_error(GL_INVALID_ENUM); return; }
    GLRenderer_beginImmediate(currentRenderer, mode);
}
API(void, glEnd, (void)) {
    if (!ready()) return;
    if (!currentRenderer->activeMesh) { set_error(GL_INVALID_OPERATION); return; }
    GLRenderer_endImmediate(currentRenderer);
}
API(void, glVertex4f, (GLfloat x, GLfloat y, GLfloat z, GLfloat w)) {
    if (!ready()) return;
    if (!currentRenderer->activeMesh) { set_error(GL_INVALID_OPERATION); return; }
    GLRenderer_addVertex(currentRenderer,x,y,z,w);
}
API(void, glVertex3f, (GLfloat x, GLfloat y, GLfloat z)) { api_glVertex4f(x,y,z,1); }
API(void, glVertex2f, (GLfloat x, GLfloat y)) { api_glVertex4f(x,y,0,1); }
API(void, glVertex3fv, (const GLfloat* v)) { api_glVertex3f(v[0],v[1],v[2]); }
API(void, glColor4f, (GLfloat r, GLfloat g, GLfloat b, GLfloat a)) {
    if (!ready()) return;
    const float value[] = {r,g,b,a};
    GLRenderer_setCurrentAttrib(currentRenderer, COLOR_ARRAY_INDEX, value);
    if (currentRenderer->state.colorMaterial.enabled)
        GLRenderer_setMaterialParams(currentRenderer, currentRenderer->state.colorMaterial.face,
            currentRenderer->state.colorMaterial.mode, (void*)value);
}
API(void, glColor3f, (GLfloat r, GLfloat g, GLfloat b)) { api_glColor4f(r,g,b,1); }
API(void, glColor4fv, (const GLfloat* v)) { api_glColor4f(v[0],v[1],v[2],v[3]); }
API(void, glColor4ub, (GLubyte r, GLubyte g, GLubyte b, GLubyte a)) { api_glColor4f(r/255.f,g/255.f,b/255.f,a/255.f); }
API(void, glNormal3f, (GLfloat x, GLfloat y, GLfloat z)) {
    if (!ready()) return;
    const float value[] = {x,y,z}; GLRenderer_setCurrentAttrib(currentRenderer, NORMAL_ARRAY_INDEX, value);
}
API(void, glTexCoord2f, (GLfloat s, GLfloat t)) {
    if (!ready()) return;
    const float value[] = {s,t,0,1}; GLRenderer_setCurrentAttrib(currentRenderer, TEXCOORD_ARRAY_INDEX, value);
}
API(void, glMatrixMode, (GLenum mode)) {
    if (!state_change()) return;
    if (mode < GL_MODELVIEW || mode > GL_TEXTURE) { set_error(GL_INVALID_ENUM); return; }
    currentRenderer->matrixIndex = mode - GL_MODELVIEW;
}
API(void, glLoadIdentity, (void)) { if (state_change()) mat4_identity(GLRenderer_getCurrentMatrix(currentRenderer)); }
API(void, glLoadMatrixf, (const GLfloat* matrix)) {
    if (state_change()) memcpy(GLRenderer_getCurrentMatrix(currentRenderer),matrix,MAT4_SIZE);
}
API(void, glMultMatrixf, (const GLfloat* matrix)) {
    if (!state_change()) return;
    float* current = GLRenderer_getCurrentMatrix(currentRenderer);
    mat4_multiply(current, current, (float*)matrix);
}
API(void, glPushMatrix, (void)) { if (state_change()) GLRenderer_pushMatrix(currentRenderer); }
API(void, glPopMatrix, (void)) { if (state_change()) GLRenderer_popMatrix(currentRenderer); }
API(void, glTranslatef, (GLfloat x, GLfloat y, GLfloat z)) {
    if (!state_change()) return;
    float* m = GLRenderer_getCurrentMatrix(currentRenderer); mat4_translate(m,m,x,y,z);
}
API(void, glScalef, (GLfloat x, GLfloat y, GLfloat z)) {
    if (!state_change()) return;
    float* m = GLRenderer_getCurrentMatrix(currentRenderer); mat4_scale(m,m,x,y,z);
}
API(void, glRotatef, (GLfloat angle, GLfloat x, GLfloat y, GLfloat z)) {
    if (!state_change()) return;
    float* m = GLRenderer_getCurrentMatrix(currentRenderer); mat4_rotate(m,m,angle * (3.14159265358979323846f / 180.f),x,y,z);
}
API(void, glOrtho, (double l,double r,double b,double t,double n,double f)) {
    if (!state_change()) return;
    if (l==r || b==t || n==f) { set_error(GL_INVALID_VALUE); return; }
    float m[16]; mat4_ortho(m,l,r,t,b,n,f); api_glMultMatrixf(m);
}
API(GLuint, glCreateShader, (GLenum type)) {
    if (!state_change()) return 0;
    if (type != GL_VERTEX_SHADER && type != GL_FRAGMENT_SHADER) { set_error(GL_INVALID_ENUM); return 0; }
    return ShaderConverter_createShader(type);
}
API(void, glShaderSource, (GLuint id, GLsizei count, const GLchar* const* strings, const GLint* lengths)) {
    if (!state_change()) return;
    if (!ShaderConverter_getShader(id)) { set_error(GL_INVALID_VALUE); return; }
    if (!ShaderConverter_setShaderSource(id,count,strings,lengths)) set_error(GL_INVALID_VALUE);
}
API(void, glCompileShader, (GLuint id)) {
    if (!state_change()) return;
    if (!ShaderConverter_getShader(id)) { set_error(GL_INVALID_VALUE); return; }
    ShaderConverter_compileShader(id);
}
API(void, glGetShaderiv, (GLuint id, GLenum pname, GLint* result)) {
    if (state_change()) ShaderConverter_getShaderiv(id,pname,result);
}
API(void, glGetShaderInfoLog, (GLuint id, GLsizei size, GLsizei* length, GLchar* log)) {
    if (state_change()) glGetShaderInfoLog(id,size,length,log);
}
API(void, glGetShaderSource, (GLuint id, GLsizei size, GLsizei* length, GLchar* text)) {
    if (!state_change()) return;
    if (size < 0) { set_error(GL_INVALID_VALUE); return; }
    ShaderObject* shader = ShaderConverter_getShader(id);
    if (!shader) { set_error(GL_INVALID_VALUE); return; }
    const char* source = shader->source ? shader->source : "";
    size_t n = size > 0 ? MIN(strlen(source), (size_t)size-1) : 0;
    if (size > 0 && text) { memcpy(text,source,n); text[n] = 0; }
    if (length) *length = n;
}
API(void, glDeleteShader, (GLuint id)) { if (state_change()) ShaderConverter_deleteShader(id); }
API(GLuint, glCreateProgram, (void)) { return state_change() ? ShaderConverter_createProgram() : 0; }
API(void, glAttachShader, (GLuint program, GLuint shader)) {
    if (state_change()) ShaderConverter_attachShader(program,shader);
}
API(void, glDetachShader, (GLuint program, GLuint shader)) {
    if (state_change()) ShaderConverter_detachShader(program,shader);
}
API(void, glLinkProgram, (GLuint program)) { if (state_change()) ShaderConverter_linkProgram(program); }
API(void, glGetProgramiv, (GLuint id, GLenum pname, GLint* result)) {
    if (state_change()) ShaderConverter_getProgramiv(id,pname,result);
}
API(void, glGetProgramInfoLog, (GLuint id, GLsizei size, GLsizei* length, GLchar* log)) {
    if (state_change()) glGetProgramInfoLog(id,size,length,log);
}
API(void, glUseProgram, (GLuint id)) {
    if (!state_change()) return;
    ShaderProgram* p = ShaderConverter_getProgram(id);
    if (id && !p) { set_error(GL_INVALID_VALUE); return; }
    if (id) {
        GLint linked; glGetProgramiv(id,GL_LINK_STATUS,&linked);
        if (!linked) { set_error(GL_INVALID_OPERATION); return; }
    }
    glUseProgram(id);
    currentRenderer->clientState.program = p;
}
API(void, glDeleteProgram, (GLuint id)) {
    if (!state_change()) return;
    if (currentRenderer->clientState.program && currentRenderer->clientState.program->id == id) {
        set_error(GL_INVALID_OPERATION); return; /* Deferred program deletion is pending. */
    }
    ShaderConverter_deleteProgram(id);
}
API(GLint, glGetUniformLocation, (GLuint id, const GLchar* name)) {
    return state_change() ? glGetUniformLocation(id,name) : -1;
}
API(void, glUniform1i, (GLint location, GLint value)) { if (state_change()) glUniform1i(location,value); }
API(void, glUniform4f, (GLint location, GLfloat x, GLfloat y, GLfloat z, GLfloat w)) {
    if (state_change()) glUniform4f(location,x,y,z,w);
}
API(void, glGetIntegerv, (GLenum pname, GLint* params)) {
    if (!state_change()) return;
    switch (pname) {
        case GL_MATRIX_MODE: *params = GL_MODELVIEW + currentRenderer->matrixIndex; return;
        case GL_CURRENT_PROGRAM: *params = currentRenderer->clientState.program ? currentRenderer->clientState.program->id : 0; return;
        case GL_NUM_EXTENSIONS: *params = 0; return;
        default: glGetIntegerv(pname, params); return;
    }
}
API(void, glGetFloatv, (GLenum pname, GLfloat* params)) {
    if (!state_change()) return;
    switch (pname) {
        case GL_MODELVIEW_MATRIX: case GL_PROJECTION_MATRIX: case GL_TEXTURE_MATRIX:
        case GL_CURRENT_COLOR: case GL_CURRENT_NORMAL: case GL_CURRENT_TEXTURE_COORDS:
            GLRenderer_getParamsv(currentRenderer,pname,GL_FLOAT,params); return;
        default: glGetFloatv(pname,params); return;
    }
}
