#include "gl_context.h"
pthread_mutex_t glx_context_mutex = PTHREAD_MUTEX_INITIALIZER;
static const char* extensions[]={
    "GL_ARB_multitexture","GL_ARB_vertex_buffer_object","GL_ARB_vertex_array_object",
    "GL_ARB_shader_objects","GL_ARB_vertex_shader","GL_ARB_fragment_shader","GL_ARB_shading_language_100",
    "GL_ARB_texture_non_power_of_two","GL_ARB_texture_rg","GL_ARB_texture_float","GL_ARB_texture_rectangle",
    "GL_ARB_framebuffer_object","GL_EXT_framebuffer_object","GL_EXT_framebuffer_blit","GL_EXT_framebuffer_multisample",
    "GL_ARB_draw_buffers","GL_ARB_draw_instanced","GL_ARB_instanced_arrays","GL_ARB_draw_elements_base_vertex",
    "GL_ARB_map_buffer_range","GL_ARB_copy_buffer","GL_ARB_uniform_buffer_object","GL_ARB_sampler_objects","GL_ARB_sync",
    "GL_ARB_texture_compression","GL_EXT_texture_compression_s3tc","GL_EXT_bgra",
    "GL_EXT_multi_draw_arrays","GL_EXT_draw_range_elements","GL_EXT_texture_edge_clamp",
    "GL_EXT_blend_color","GL_EXT_blend_minmax",
    "GL_EXT_blend_subtract","GL_EXT_blend_func_separate","GL_EXT_blend_equation_separate"
};
static char extension_string[2048], anisotropic_string[2048];
static pthread_once_t extension_once=PTHREAD_ONCE_INIT;
static const char anisotropic[]="GL_EXT_texture_filter_anisotropic";
static void make_extensions(void){
    for(unsigned i=0;i<ARRAY_SIZE(extensions);i++){if(i)strcat(extension_string," ");strcat(extension_string,extensions[i]);}
    snprintf(anisotropic_string,sizeof(anisotropic_string),"%s %s",extension_string,anisotropic);
}
const char* getGLExtensions(int* count){
    pthread_once(&extension_once,make_extensions);
    bool aniso=currentRenderer&&currentRenderer->hostAnisotropy;
    if(count)*count=ARRAY_SIZE(extensions)+aniso;
    return aniso?anisotropic_string:extension_string;
}
const char* gd_extension_at(unsigned i){
    if(i<ARRAY_SIZE(extensions))return extensions[i];
    return i==ARRAY_SIZE(extensions)&&currentRenderer&&currentRenderer->hostAnisotropy?anisotropic:NULL;
}
