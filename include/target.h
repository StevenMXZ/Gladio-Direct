#ifndef GD_TARGET_H
#define GD_TARGET_H
#include "direct.h"
#include <stdint.h>
#include <stdbool.h>
typedef struct GDTarget GDTarget;
/* kind: 0 for pbuffer, -1 for private render AHB, 24/32 for exported AHB. */
GDTarget* gd_target_create(int width, int height, int kind);
void gd_target_destroy(GDTarget* target);
bool gd_target_enable_direct(GDTarget* target, GDTarget* depthOwner);
bool gd_context_can_direct(void);
int gd_context_direct_height(unsigned target);
bool gd_context_has_direct(void);
void gd_context_update_clip(void);
void gd_invalidate_resolve_metadata(void);
bool gd_context_resolve_direct_msaa(int sx0,int sy0,int sx1,int sy1,int dx0,int dy0,int dx1,int dy1,unsigned mask,unsigned filter);
int gd_clip_y(int height, int y, int extent);
int gd_context_copy_unflipped(GDTarget* target);
void gd_glx_release_thread(void);
int gd_glx_require_unflipped(const char* reason);
struct ThreadPool;
struct ThreadPool* gd_decode_pool(void);
int gd_context_prepare_present(GDTarget*);
bool gd_present_can_fence(void);
bool gd_present_can_fence_fd(void);
void* gd_present_create_fence(uint64_t* create_ns, uint64_t* flush_ns);
int gd_present_create_fence_fd(uint64_t* create_ns, uint64_t* flush_ns);
bool gd_present_wait_fence(void* fence);
void gd_present_destroy_fence(void* fence);
#ifdef GLADIO_HOST_X11_TEST
int gd_test_read_present(GDTarget*,int,int,void*);
#endif
int gd_glx_flush_front(bool finish);
int gd_target_send(GDTarget* target, int socket_fd);
int gd_context_bind(GDContext* context, GDTarget* draw, GDTarget* read);
GDContext* gd_context_current(void);
const char* gd_host_renderer(void);
unsigned gd_context_id(GDContext*);
void gd_collect_shared(void);
void gd_delete_shared_buffer(unsigned id);
void gd_delete_shared_texture(unsigned id);
unsigned gd_default_framebuffer(unsigned target);
#endif
