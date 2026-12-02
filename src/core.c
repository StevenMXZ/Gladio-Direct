#include "gl_context.h"

pthread_mutex_t glx_context_mutex = PTHREAD_MUTEX_INITIALIZER;

/* Desktop names for implemented behavior. Format-dependent features are added
   only when GLES reports the required renderability. */
static const char* extensions[] = {"GL_ARB_multitexture",
                                   "GL_ARB_vertex_buffer_object",
                                   "GL_ARB_vertex_array_object",
                                   "GL_ARB_shader_objects",
                                   "GL_ARB_vertex_shader",
                                   "GL_ARB_fragment_shader",
                                   "GL_ARB_shading_language_100",
                                   "GL_ARB_texture_non_power_of_two",
                                   "GL_ARB_texture_rg",
                                   "GL_EXT_texture_rg",
                                   "GL_ARB_texture_float",
                                   "GL_ARB_texture_rectangle",
                                   "GL_ARB_texture_cube_map",
                                   "GL_EXT_texture_cube_map",
                                   "GL_ARB_texture_mirrored_repeat",
                                   "GL_EXT_texture_edge_clamp",
                                   "GL_SGIS_texture_edge_clamp",
                                   "GL_ARB_texture_env_add",
                                   "GL_EXT_texture_env_add",
                                   "GL_ARB_texture_env_combine",
                                   "GL_EXT_texture_env_combine",
                                   "GL_ARB_texture_env_dot3",
                                   "GL_EXT_texture_env_dot3",
                                   "GL_ARB_texture_swizzle",
                                   "GL_EXT_texture_swizzle",
                                   "GL_ARB_depth_texture",
                                   "GL_ARB_shadow",
                                   "GL_EXT_packed_depth_stencil",
                                   "GL_ARB_depth_buffer_float",
                                   "GL_ARB_framebuffer_object",
                                   "GL_EXT_framebuffer_object",
                                   "GL_EXT_framebuffer_blit",
                                   "GL_EXT_framebuffer_multisample",
                                   "GL_ARB_draw_buffers",
                                   "GL_ARB_draw_instanced",
                                   "GL_ARB_instanced_arrays",
                                   "GL_ARB_draw_elements_base_vertex",
                                   "GL_EXT_draw_range_elements",
                                   "GL_EXT_multi_draw_arrays",
                                   "GL_ARB_map_buffer_range",
                                   "GL_ARB_copy_buffer",
                                   "GL_ARB_uniform_buffer_object",
                                   "GL_ARB_sampler_objects",
                                   "GL_ARB_sync",
                                   "GL_ARB_texture_compression",
                                   "GL_EXT_texture_compression_s3tc",
                                   "GL_EXT_texture_compression_dxt1",
                                   "GL_EXT_bgra",
                                   "GL_EXT_blend_color",
                                   "GL_EXT_blend_minmax",
                                   "GL_EXT_blend_subtract",
                                   "GL_EXT_blend_func_separate",
                                   "GL_EXT_blend_equation_separate",
                                   "GL_ARB_window_pos",
                                   "GL_EXT_compiled_vertex_array"};
static const char* optional[] = {"GL_EXT_texture_filter_anisotropic", "GL_EXT_color_buffer_float",
                                 "GL_EXT_color_buffer_half_float"};
static const char* extension_at(unsigned number, unsigned mask) {
    if (number < ARRAY_SIZE(extensions))
        return extensions[number];
    number -= ARRAY_SIZE(extensions);
    for (unsigned i = 0; i < ARRAY_SIZE(optional); i++) {
        if ((mask & (1u << i)) && number-- == 0)
            return optional[i];
    }
    return NULL;
}
static unsigned optional_mask(void) {
    if (!currentRenderer)
        return 0;
    return currentRenderer->hostAnisotropy | currentRenderer->hostColorFloat << 1 |
           currentRenderer->hostColorHalfFloat << 2;
}
static char extension_strings[1u << ARRAY_SIZE(optional)][4096];
static pthread_once_t extension_once = PTHREAD_ONCE_INIT;
static void make_extensions(void) {
    for (unsigned mask = 0; mask < ARRAY_SIZE(extension_strings); mask++) {
        char* out = extension_strings[mask];
        for (unsigned i = 0;; i++) {
            const char* name = extension_at(i, mask);
            if (!name)
                break;
            if (i)
                *out++ = ' ';
            size_t len = strlen(name);
            memcpy(out, name, len);
            out += len;
        }
        *out = '\0';
    }
}
const char* getGLExtensions(int* count) {
    pthread_once(&extension_once, make_extensions);
    unsigned mask = optional_mask();
    if (count)
        *count = ARRAY_SIZE(extensions) + __builtin_popcount(mask);
    return extension_strings[mask];
}
const char* gd_extension_at(unsigned i) {
    return extension_at(i, optional_mask());
}
