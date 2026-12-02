#include "gladio.h"
#include "gl_renderer.h"
#include <assert.h>

static unsigned char storage[256 * 1024];
static size_t storeSize, writtenEnd;
static unsigned allocations, maps, payloads, unmaps;
static bool failMap, failUnmap;
static void noop(void) {}
static void GL_APIENTRY bind_buffer(GLenum target, GLuint id) {
    assert(target == GL_ARRAY_BUFFER && id == 7);
}
static void GL_APIENTRY buffer_data(GLenum target, GLsizeiptr size, const void *data, GLenum usage) {
    assert(target == GL_ARRAY_BUFFER && usage == GL_STREAM_DRAW);
    assert(size >= 0 && (size_t)size <= sizeof(storage));
    storeSize = size;
    writtenEnd = 0;
    memset(storage, 0xcd, sizeof(storage));
    ++allocations;
    if (data) { memcpy(storage, data, size); ++payloads; }
}
static void *GL_APIENTRY map_buffer(GLenum target, GLintptr offset, GLsizeiptr size, GLbitfield flags) {
    assert(target == GL_ARRAY_BUFFER && offset >= 0 && size > 0);
    assert(flags == (GL_MAP_WRITE_BIT | GL_MAP_INVALIDATE_RANGE_BIT | GL_MAP_UNSYNCHRONIZED_BIT));
    /* Every mapping must be disjoint from all prior writes in this store. */
    assert((size_t)offset >= writtenEnd && (size_t)offset + size <= storeSize);
    assert(!(offset & 15));
    writtenEnd = offset + size;
    ++maps;
    return failMap ? NULL : storage + offset;
}
static GLboolean GL_APIENTRY unmap_buffer(GLenum target) {
    assert(target == GL_ARRAY_BUFFER);
    ++unmaps;
    return !failUnmap;
}
static GDProc resolve(const char *name, void *user) {
    (void)user;
    if (!strcmp(name, "glBindBuffer")) return (GDProc)bind_buffer;
    if (!strcmp(name, "glBufferData")) return (GDProc)buffer_data;
    if (!strcmp(name, "glMapBufferRange")) return (GDProc)map_buffer;
    if (!strcmp(name, "glUnmapBuffer")) return (GDProc)unmap_buffer;
    return noop;
}
int main(void) {
    assert(gd_load_gles(resolve, NULL, NULL));
    GLRenderer r = {0};
    r.bufferIds[1] = 7;
    r.streamDisabled = r.mapSmallUploads = r.profile.enabled = true;
    unsigned char data[5000];
    /* Thousands of changing payloads at the same CPU address, across wraps. */
    for (unsigned i = 0; i < 10000; ++i) {
        size_t size = 17 + i % 4000;
        memset(data, (unsigned char)i, size);
        size_t offset = GLRenderer_stream(&r, GL_ARRAY_BUFFER, 1, size, data);
        assert(!memcmp(storage + offset, data, size));
    }
    assert(maps == 10000 && unmaps == maps && allocations < 100 && !payloads);
    assert(r.profile.mappedUploads == maps && !r.profile.mapFailures);
    /* A larger upload retains the known payload path; the next small one must
       allocate a new arena rather than use stale capacity/offset metadata. */
    size_t offset = GLRenderer_stream(&r, GL_ARRAY_BUFFER, 1, sizeof(data), data);
    assert(!offset && payloads == 1 && !memcmp(storage, data, sizeof(data)));
    unsigned before = allocations;
    offset = GLRenderer_stream(&r, GL_ARRAY_BUFFER, 1, 31, data);
    assert(!offset && allocations == before + 1 && !memcmp(storage, data, 31));
    /* Both failure modes fall back to a fresh payload and disable mapping. */
    failMap = true;
    before = unmaps;
    offset = GLRenderer_stream(&r, GL_ARRAY_BUFFER, 1, 31, data);
    assert(!offset && unmaps == before && !r.mapSmallUploads);
    assert(!memcmp(storage, data, 31) && r.profile.mapFailures == 1);
    failMap = false;
    r.mapSmallUploads = true;
    failUnmap = true;
    offset = GLRenderer_stream(&r, GL_ARRAY_BUFFER, 1, 31, data);
    assert(!offset && !r.mapSmallUploads && r.profile.mapFailures == 2);
    assert(!memcmp(storage, data, 31) && !r.streamCapacity[1] && !r.streamOffset[1]);
    before = maps;
    GLRenderer_stream(&r, GL_ARRAY_BUFFER, 1, 31, data);
    assert(maps == before && !memcmp(storage, data, 31));
    return 0;
}
