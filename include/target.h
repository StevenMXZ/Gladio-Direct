#ifndef GD_TARGET_H
#define GD_TARGET_H
#include "direct.h"
#include <stdint.h>
#include <stdbool.h>
typedef struct GDTarget GDTarget;
GDTarget* gd_target_create(int width, int height, int native_buffer);
void gd_target_destroy(GDTarget* target);
void gd_target_acquire(GDTarget*);
void gd_target_release(GDTarget*);
int gd_context_prepare_present(void);
const char* gd_host_renderer(void);
bool gd_host_has_extension(const char* name);
struct ThreadPool;
struct ThreadPool* gd_decode_pool(void);
int gd_context_copy_target(GDTarget*);
void gd_glx_flush_front(void);
int gd_target_send(GDTarget* target, int socket_fd);
int gd_context_bind(GDContext* context, GDTarget* draw, GDTarget* read);
GDContext* gd_context_current(void);
unsigned gd_context_id(GDContext*);
void gd_collect_shared(void);
void gd_delete_shared_buffer(unsigned id);
void gd_delete_shared_texture(unsigned id);
unsigned gd_default_framebuffer(unsigned target);
#endif
