#include "direct.h"
#include <GLES3/gl32.h>
#include <assert.h>
#include <dlfcn.h>
#include <stdio.h>
#include <string.h>
#define LOAD(type, var, name) type var = (type)dlsym(library,name); assert(var)
static void check_shader(GLuint id, PFNGLGETSHADERIVPROC get, PFNGLGETSHADERINFOLOGPROC log) {
    GLint ok; get(id,GL_COMPILE_STATUS,&ok);
    if (!ok) { char text[2048]; log(id,sizeof(text),NULL,text); fprintf(stderr,"compile: %s\n",text); }
    assert(ok);
}
int main(int argc, char** argv) {
    assert(argc == 2);
    void* library = dlopen(argv[1],RTLD_NOW|RTLD_LOCAL); assert(library);
    LOAD(PFNGLCREATESHADERPROC, create_shader, "glCreateShader");
    LOAD(PFNGLSHADERSOURCEPROC, source, "glShaderSource");
    LOAD(PFNGLCOMPILESHADERPROC, compile, "glCompileShader");
    LOAD(PFNGLGETSHADERIVPROC, get_shader, "glGetShaderiv");
    LOAD(PFNGLGETSHADERINFOLOGPROC, shader_log, "glGetShaderInfoLog");
    LOAD(PFNGLGETSHADERSOURCEPROC, get_source, "glGetShaderSource");
    LOAD(PFNGLCREATEPROGRAMPROC, create_program, "glCreateProgram");
    LOAD(PFNGLATTACHSHADERPROC, attach, "glAttachShader");
    LOAD(PFNGLLINKPROGRAMPROC, link, "glLinkProgram");
    LOAD(PFNGLGETPROGRAMIVPROC, get_program, "glGetProgramiv");
    LOAD(PFNGLGETPROGRAMINFOLOGPROC, program_log, "glGetProgramInfoLog");
    LOAD(PFNGLDELETEPROGRAMPROC, delete_program, "glDeleteProgram");
    LOAD(PFNGLDELETESHADERPROC, delete_shader, "glDeleteShader");
    LOAD(PFNGLUSEPROGRAMPROC, use, "glUseProgram");
    LOAD(PFNGLVIEWPORTPROC, viewport, "glViewport");
    LOAD(PFNGLREADPIXELSPROC, pixels, "glReadPixels");
    void (*begin)(GLenum) = dlsym(library,"glBegin");
    void (*vertex)(GLfloat,GLfloat) = dlsym(library,"glVertex2f");
    void (*end)(void) = dlsym(library,"glEnd");
    GDContext* ctx = gd_context_create(16,16,NULL); assert(ctx);
    assert(gd_context_make_current(ctx));
    /* Wine's fullscreen gamma pass indexes constant positions by gl_VertexID.
       GLES already implements this builtin; it must not become gd_VertexID. */
    GLuint gamma=create_shader(GL_VERTEX_SHADER);
    const char* gamma_source="#version 330\nconst vec2 positions[3] = vec2[3](vec2(-1.0,-1.0),vec2(3.0,-1.0),vec2(-1.0,3.0));\nvoid main(){gl_Position=vec4(positions[gl_VertexID],float(gl_InstanceID),1.0);}\n";
    source(gamma,1,&gamma_source,NULL);compile(gamma);check_shader(gamma,get_shader,shader_log);
    delete_shader(gamma);
    GLuint vs = create_shader(GL_VERTEX_SHADER), fs = create_shader(GL_FRAGMENT_SHADER);
    const char* vparts[] = {"#version 120\nvoid main(){gl_", "Position=gl_Vertex;}\n"};
    source(vs,2,vparts,NULL); compile(vs); check_shader(vs,get_shader,shader_log);
    compile(vs);check_shader(vs,get_shader,shader_log);
    const char* good = "#version 120\nvoid main(){gl_FragColor=vec4(0.0,1.0,0.0,1.0);}\n";
    GLint length = strlen(good);
    char with_garbage[256]; snprintf(with_garbage,sizeof(with_garbage),"%sINVALID_GARBAGE",good);
    const char* fparts[] = {with_garbage};
    source(fs,1,fparts,&length); compile(fs); check_shader(fs,get_shader,shader_log);
    char returned[256]; GLsizei returned_length;
    get_source(fs,sizeof(returned),&returned_length,returned);
    assert(returned_length == length && !strcmp(returned,good));
    /* Source replacement is not recompilation; link uses the last compiled source. */
    const char* bad = "#version 120\nvoid main(){gl_FragColor=undefined_identifier;}\n";
    source(fs,1,&bad,NULL);
    GLuint program = create_program(); attach(program,vs); attach(program,fs);
    for (int i=0;i<2;++i) {
        link(program); GLint ok; get_program(program,GL_LINK_STATUS,&ok);
        if (!ok) { char log[2048]; program_log(program,sizeof(log),NULL,log); fprintf(stderr,"link: %s\n",log); }
        assert(ok); /* No duplicate injected declarations on relink. */
    }
    use(program); viewport(0,0,16,16);
    begin(GL_TRIANGLES); vertex(-1,-1); vertex(1,-1); vertex(0,1); end();
    unsigned char pixel[4]; pixels(8,6,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
    assert(pixel[1] > 240 && pixel[0] < 10 && pixel[2] < 10);
    use(0);
    GDContext* shared = gd_context_create(16,16,ctx); assert(shared);
    gd_context_destroy(ctx);
    assert(gd_context_make_current(shared));
    ctx = shared;
    use(program); /* Metadata and EGL objects survive the creator context. */
    use(0);
    compile(fs); GLint ok; get_shader(fs,GL_COMPILE_STATUS,&ok); assert(!ok);
    char log[2048]; GLsizei n; shader_log(fs,sizeof(log),&n,log); assert(n > 0);
    source(fs,1,&good,NULL); compile(fs); check_shader(fs,get_shader,shader_log);
    /* A deleted shader attached to two programs must survive deleting only one. */
    GLuint second = create_program(); attach(second,fs); attach(second,vs);
    delete_shader(fs); delete_program(program);
    link(second); get_program(second,GL_LINK_STATUS,&ok); assert(ok);
    use(second);delete_program(second);get_program(second,GL_DELETE_STATUS,&ok);assert(ok);
    /* A bound deleted program is still valid until unbound. */
    begin(GL_TRIANGLES);vertex(-1,-1);vertex(1,-1);vertex(0,1);end();
    pixels(8,6,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);assert(pixel[1]>240);
    use(0);delete_shader(vs);
    gd_context_destroy(ctx); assert(gd_context_release());
    assert(gd_runtime_shutdown());
    return 0;
}
