#include "direct.h"
#include <GLES3/gl32.h>
#include <assert.h>
#include <dlfcn.h>
#include <stdio.h>
#define LOAD(type, n)                                                                              \
    type n = (type)dlsym(lib, #n);                                                                 \
    assert(n)
static void check(GLuint program, PFNGLGETPROGRAMIVPROC get, PFNGLGETPROGRAMINFOLOGPROC log) {
    GLint ok;
    get(program, GL_LINK_STATUS, &ok);
    if (!ok) {
        char text[1024];
        log(program, sizeof(text), NULL, text);
        fprintf(stderr, "shadow link: %s\n", text);
    }
    assert(ok);
}
int main(int argc, char **argv) {
    assert(argc == 2);
    void *lib = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
    assert(lib);
    LOAD(PFNGLCREATESHADERPROC, glCreateShader);
    LOAD(PFNGLSHADERSOURCEPROC, glShaderSource);
    LOAD(PFNGLCOMPILESHADERPROC, glCompileShader);
    LOAD(PFNGLGETSHADERIVPROC, glGetShaderiv);
    LOAD(PFNGLCREATEPROGRAMPROC, glCreateProgram);
    LOAD(PFNGLATTACHSHADERPROC, glAttachShader);
    LOAD(PFNGLLINKPROGRAMPROC, glLinkProgram);
    LOAD(PFNGLGETPROGRAMIVPROC, glGetProgramiv);
    LOAD(PFNGLGETPROGRAMINFOLOGPROC, glGetProgramInfoLog);
    LOAD(PFNGLGETATTACHEDSHADERSPROC, glGetAttachedShaders);
    LOAD(PFNGLUSEPROGRAMPROC, glUseProgram);
    LOAD(PFNGLDELETESHADERPROC, glDeleteShader);
    LOAD(PFNGLDELETEPROGRAMPROC, glDeleteProgram);
    LOAD(PFNGLDETACHSHADERPROC, glDetachShader);
    LOAD(PFNGLCLEARCOLORPROC, glClearColor);
    LOAD(PFNGLCLEARPROC, glClear);
    LOAD(PFNGLCOLORMASKPROC, glColorMask);
    LOAD(PFNGLENABLEPROC, glEnable);
    LOAD(PFNGLDEPTHFUNCPROC, glDepthFunc);
    LOAD(PFNGLSTENCILFUNCPROC, glStencilFunc);
    LOAD(PFNGLSTENCILOPPROC, glStencilOp);
    LOAD(PFNGLDRAWARRAYSPROC, glDrawArrays);
    LOAD(PFNGLVERTEXATTRIBPOINTERPROC, glVertexAttribPointer);
    LOAD(PFNGLENABLEVERTEXATTRIBARRAYPROC, glEnableVertexAttribArray);
    LOAD(PFNGLREADPIXELSPROC, glReadPixels);
    LOAD(PFNGLGETERRORPROC, glGetError);
    GDContext *ctx = gd_context_create(32, 32, NULL);
    assert(ctx && gd_context_make_current(ctx));
    const char *vs = "#version 150\nin vec4 position;void main(){gl_Position=position;}";
    const char *fs = "#version 150\nout vec4 color;void main(){color=vec4(1,0,0,1);}";
    GLuint vertex = glCreateShader(GL_VERTEX_SHADER), fragment = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(vertex, 1, &vs, NULL);
    glCompileShader(vertex);
    GLint ok;
    glGetShaderiv(vertex, GL_COMPILE_STATUS, &ok);
    assert(ok);
    glShaderSource(fragment, 1, &fs, NULL);
    glCompileShader(fragment);
    glGetShaderiv(fragment, GL_COMPILE_STATUS, &ok);
    assert(ok);
    GLuint shadow = glCreateProgram();
    glAttachShader(shadow, vertex);
    glLinkProgram(shadow);
    check(shadow, glGetProgramiv, glGetProgramInfoLog);
    GLint attachments;
    glGetProgramiv(shadow, GL_ATTACHED_SHADERS, &attachments);
    assert(attachments == 1);
    GLuint attached[3] = {0};
    GLsizei written;
    glGetAttachedShaders(shadow, 3, &written, attached);
    assert(written == 1 && attached[0] == vertex);
    /* Relinking must not accumulate private stages or expose them. */
    glLinkProgram(shadow);
    check(shadow, glGetProgramiv, glGetProgramInfoLog);
    GLuint color = glCreateProgram();
    glAttachShader(color, vertex);
    glAttachShader(color, fragment);
    glLinkProgram(color);
    check(color, glGetProgramiv, glGetProgramInfoLog);
    LOAD(PFNGLGETATTRIBLOCATIONPROC, glGetAttribLocation);
    GLint pos = glGetAttribLocation(shadow, "position");
    assert(pos >= 0);
    const GLfloat triangle[] = {-1, -1, 0, 1, 1, -1, 0, 1, 0, 1, 0, 1};
    glVertexAttribPointer(pos, 4, GL_FLOAT, GL_FALSE, 0, triangle);
    glEnableVertexAttribArray(pos);
    glClearColor(0, 0, 1, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glEnable(GL_STENCIL_TEST);
    glStencilFunc(GL_ALWAYS, 7, 255);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    glUseProgram(shadow);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    unsigned char pixel[4];
    glReadPixels(16, 12, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
    assert(pixel[2] > 240 && pixel[0] < 10);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDepthFunc(GL_EQUAL);
    glStencilFunc(GL_EQUAL, 7, 255);
    glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
    glUseProgram(color);
    pos = glGetAttribLocation(color, "position");
    assert(pos >= 0);
    glVertexAttribPointer(pos, 4, GL_FLOAT, GL_FALSE, 0, triangle);
    glEnableVertexAttribArray(pos);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glReadPixels(16, 12, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
    assert(pixel[0] > 240 && pixel[2] < 10);
    /* Explicit fragment stages still take effect when added/removed. */
    glUseProgram(0);
    glAttachShader(shadow, fragment);
    glLinkProgram(shadow);
    check(shadow, glGetProgramiv, glGetProgramInfoLog);
    glGetProgramiv(shadow, GL_ATTACHED_SHADERS, &attachments);
    assert(attachments == 2);
    glClear(GL_COLOR_BUFFER_BIT);
    glUseProgram(shadow);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glReadPixels(16, 12, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
    assert(pixel[0] > 240 && pixel[2] < 10);
    glUseProgram(0);
    glDetachShader(shadow, fragment);
    glLinkProgram(shadow);
    check(shadow, glGetProgramiv, glGetProgramInfoLog);
    glGetAttachedShaders(shadow, 3, &written, attached);
    assert(written == 1 && attached[0] == vertex);
    GLuint empty = glCreateProgram();
    glLinkProgram(empty);
    glGetProgramiv(empty, GL_LINK_STATUS, &ok);
    assert(!ok);
    const char *badSource = "#version 150\nvoid main(){gl_Position=undefined_position;}";
    GLuint bad = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(bad, 1, &badSource, NULL);
    glCompileShader(bad);
    glGetShaderiv(bad, GL_COMPILE_STATUS, &ok);
    assert(!ok);
    GLuint broken = glCreateProgram();
    glAttachShader(broken, bad);
    glLinkProgram(broken);
    glGetProgramiv(broken, GL_LINK_STATUS, &ok);
    assert(!ok);
    glDeleteProgram(broken);
    glDeleteShader(bad);
    assert(glGetError() == GL_NO_ERROR);
    glDeleteProgram(empty);
    glDeleteProgram(shadow);
    glDeleteProgram(color);
    glDeleteShader(vertex);
    glDeleteShader(fragment);
    assert(gd_context_release());
    gd_context_destroy(ctx);
    assert(gd_runtime_shutdown());
    dlclose(lib);
    return 0;
}
