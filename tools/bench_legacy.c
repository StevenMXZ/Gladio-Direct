/* Synthetic submission benchmark; this is not a game/device FPS benchmark.
 * cc -O2 tools/bench_legacy.c -ldl -o bench_legacy
 * EGL_PLATFORM=surfaceless LIBGL_ALWAYS_SOFTWARE=1 ./bench_legacy libGL.so.1 client
 * Modes: vbo, client (high first index), sparse. Optional final argument: points.
 */
#include <GLES3/gl32.h>
#include <assert.h>
#include <dlfcn.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#define LOAD(type, var, name)                                                                                \
    type var = (type)dlsym(lib, name);                                                                       \
    assert(var)
static double now(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec / 1e9;
}
int main(int argc, char **argv) {
    assert(argc >= 3);
    void *lib = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
    assert(lib);
    void *(*create)(int, int, void *) = dlsym(lib, "gd_context_create");
    int (*make_current)(void *) = dlsym(lib, "gd_context_make_current");
    void (*destroy)(void *) = dlsym(lib, "gd_context_destroy");
    int (*release)(void) = dlsym(lib, "gd_context_release");
    int (*shutdown)(void) = dlsym(lib, "gd_runtime_shutdown");
    void *ctx = create(64, 64, NULL);
    assert(ctx && make_current(ctx));
    LOAD(PFNGLGENBUFFERSPROC, gen, "glGenBuffers");
    LOAD(PFNGLBINDBUFFERPROC, bind, "glBindBuffer");
    LOAD(PFNGLBUFFERDATAPROC, data, "glBufferData");
    LOAD(PFNGLDRAWELEMENTSPROC, draw, "glDrawElements");
    LOAD(PFNGLFINISHPROC, finish, "glFinish");
    LOAD(PFNGLGETERRORPROC, error, "glGetError");
    LOAD(PFNGLENABLEPROC, enable, "glEnable");
    void (*pointer)(int, GLenum, GLsizei, const void *) = dlsym(lib, "glVertexPointer");
    void (*enable_client)(GLenum) = dlsym(lib, "glEnableClientState");
    bool vbo = !strcmp(argv[2], "vbo"), sparse = !strcmp(argv[2], "sparse");
    GLfloat(*vertices)[2] = calloc(65536, sizeof(*vertices));
    assert(vertices);
    GLushort indices[384];
    for (unsigned i = 0; i < 384; i++) {
        unsigned index = vbo ? i : sparse ? i * 157 : 60000 + i;
        indices[i] = index;
        vertices[index][0] = i % 3 == 0 ? -.32 : i % 3 == 1 ? -.30 : -.31;
        vertices[index][1] = i % 3 == 2 ? .02 : 0;
    }
    if (vbo) {
        GLuint ids[2];
        gen(2, ids);
        bind(GL_ARRAY_BUFFER, ids[0]);
        data(GL_ARRAY_BUFFER, 384 * sizeof(*vertices), vertices, GL_STATIC_DRAW);
        bind(GL_ELEMENT_ARRAY_BUFFER, ids[1]);
        data(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);
    }
    pointer(2, GL_FLOAT, 0, vbo ? NULL : vertices);
    enable_client(0x8074);
    if (argc > 3)
        enable(0x0b10); // GL_POINT_SMOOTH with a triangle workload.
    const void *input = vbo ? NULL : indices;
    for (unsigned i = 0; i < 100; i++)
        draw(GL_TRIANGLES, 384, GL_UNSIGNED_SHORT, input);
    finish();
    assert(!error());
    printf("{\"case\":\"%s\",\"points_state\":%s,\"draws\":1000,\"times_ms\":[", argv[2],
           argc > 3 ? "true" : "false");
    for (unsigned trial = 0; trial < 3; trial++) {
        double start = now();
        for (unsigned i = 0; i < 1000; i++)
            draw(GL_TRIANGLES, 384, GL_UNSIGNED_SHORT, input);
        finish();
        assert(!error());
        printf("%s%.3f", trial ? "," : "", (now() - start) * 1000);
    }
    puts("]}");
    free(vertices);
    destroy(ctx);
    assert(release() && shutdown());
    return 0;
}
