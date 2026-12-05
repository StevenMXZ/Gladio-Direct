#include "direct.h"
#include <GLES3/gl32.h>
#include <assert.h>
#include <dlfcn.h>
#include <stdio.h>
#include <string.h>

#define LOAD(type, var, name) type var = (type)dlsym(library, name); assert(var)
#define GL_BUFFER_IMMUTABLE_STORAGE_DESKTOP 0x821f
#define GL_DYNAMIC_STORAGE_BIT_DESKTOP 0x0100
#define GL_QUERY_COUNTER_BITS_DESKTOP 0x8864
#define GL_TIMESTAMP_DESKTOP 0x8e28
#define GL_CLAMP_TO_BORDER_DESKTOP 0x812d
#define GL_TEXTURE_BORDER_COLOR_DESKTOP 0x1004
#define GL_DEPTH_CLAMP_DESKTOP 0x864f

typedef void (*BufferStorage)(GLenum, GLsizeiptr, const void*, GLbitfield);
typedef void (*GetBufferSubData)(GLenum, GLintptr, GLsizeiptr, void*);
typedef void (*QueryCounter)(GLuint, GLenum);
typedef void (*GetQueryObject64)(GLuint, GLenum, GLuint64*);

static int has_extension(const char* list, const char* name) {
    size_t size = strlen(name);
    for (const char* p = list; (p = strstr(p, name)); p += size) {
        if ((p == list || p[-1] == ' ') && (p[size] == '\0' || p[size] == ' '))
            return 1;
    }
    return 0;
}

int main(int argc, char** argv) {
    assert(argc == 2);
    void* library = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
    assert(library);
    GDContext* context = gd_context_create(8, 8, NULL);
    assert(context && gd_context_make_current(context));
    LOAD(PFNGLGETSTRINGPROC, string, "glGetString");
    LOAD(PFNGLGETSTRINGIPROC, string_indexed, "glGetStringi");
    LOAD(PFNGLGETERRORPROC, error, "glGetError");
    LOAD(PFNGLGETINTEGERVPROC, get_integer, "glGetIntegerv");
    LOAD(PFNGLGETBOOLEANI_VPROC, get_boolean_indexed, "glGetBooleani_v");
    LOAD(PFNGLCOLORMASKIPROC, color_mask_indexed, "glColorMaski");
    GLboolean mask[4];
    color_mask_indexed(0, GL_FALSE, GL_TRUE, GL_FALSE, GL_TRUE);
    get_boolean_indexed(GL_COLOR_WRITEMASK, 0, mask);
    assert(!mask[0] && mask[1] && !mask[2] && mask[3]);
    color_mask_indexed(0, GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    assert(error() == GL_NO_ERROR);
    void (*clamp_color)(GLenum,GLenum)=dlsym(library,"glClampColor");
    void (*clamp_arb)(GLenum,GLenum)=dlsym(library,"glClampColorARB");
    assert(clamp_color && clamp_arb);
    GLint clamp_value=-1;
    get_integer(0x891c,&clamp_value);assert(clamp_value==0x891d);
    clamp_color(0x891c,GL_TRUE);get_integer(0x891c,&clamp_value);assert(clamp_value==GL_TRUE);
    clamp_arb(0x891c,GL_FALSE);get_integer(0x891c,&clamp_value);assert(clamp_value==GL_FALSE);
    clamp_color(0x891c,0x891d);assert(!error());

    /* GLES sample-count queries use renderbuffer storage. Desktop multisample
       texture targets expose the same format's supported sample counts. */
    LOAD(PFNGLGETINTERNALFORMATIVPROC, internal_format, "glGetInternalformativ");
    GLint rb_samples=-1, texture_samples=-2;
    internal_format(GL_RENDERBUFFER, GL_RGBA8, GL_NUM_SAMPLE_COUNTS, 1, &rb_samples);
    internal_format(GL_TEXTURE_2D_MULTISAMPLE, GL_RGBA8, GL_NUM_SAMPLE_COUNTS, 1, &texture_samples);
    assert(!error() && rb_samples==texture_samples && rb_samples>=0);

    /* Indexed enumeration and the string expose the same capability set. */
    const char* list = (const char*)string(GL_EXTENSIONS);
    GLint count;
    get_integer(GL_NUM_EXTENSIONS, &count);
    unsigned words = 1;
    for (const char* p = list; *p; p++)
        words += *p == ' ';
    assert(count >= 62 && (unsigned)count == words);
    fprintf(stderr, "%d desktop extension names exposed\n", count);
    for (int i = 0; i < count; i++)
        assert(has_extension(list, (const char*)string_indexed(GL_EXTENSIONS, i)));

    assert(has_extension(list, "GL_EXT_instanced_arrays"));
    LOAD(PFNGLVERTEXATTRIBDIVISORPROC, divisor, "glVertexAttribDivisorEXT");
    void (*attrib_i2)(GLuint,GLint,GLint)=dlsym(library,"glVertexAttribI2i");
    void (*attrib_u3)(GLuint,GLuint,GLuint,GLuint)=dlsym(library,"glVertexAttribI3ui");
    void (*get_i)(GLuint,GLenum,GLint*)=dlsym(library,"glGetVertexAttribIiv");
    void (*get_u)(GLuint,GLenum,GLuint*)=dlsym(library,"glGetVertexAttribIuiv");
    assert(attrib_i2&&attrib_u3&&get_i&&get_u);
    GLint iv[4]; GLuint uv[4];
    attrib_i2(1,-3,7);get_i(1,GL_CURRENT_VERTEX_ATTRIB,iv);
    assert(iv[0]==-3&&iv[1]==7&&iv[2]==0&&iv[3]==1);
    attrib_u3(1,11,12,13);get_u(1,GL_CURRENT_VERTEX_ATTRIB,uv);
    assert(uv[0]==11&&uv[1]==12&&uv[2]==13&&uv[3]==1);
    LOAD(PFNGLGETVERTEXATTRIBIVPROC, attrib, "glGetVertexAttribiv");
    GLint value = -1;
    divisor(2, 3);
    attrib(2, GL_VERTEX_ATTRIB_ARRAY_DIVISOR, &value);
    assert(value == 3);

    void (*normalized_attrib)(GLuint, GLubyte, GLubyte, GLubyte, GLubyte) =
        (void*)dlsym(library, "glVertexAttrib4NubARB");
    void (*get_attrib_double)(GLuint, GLenum, double*) = (void*)dlsym(library, "glGetVertexAttribdvARB");
    assert(normalized_attrib && get_attrib_double);
    double components[4];
    normalized_attrib(3, 255, 0, 0, 255);
    get_attrib_double(3, GL_CURRENT_VERTEX_ATTRIB, components);
    assert(components[0] == 1.0 && components[1] == 0.0 && components[3] == 1.0);

    assert(has_extension(list, "GL_ARB_internalformat_query"));
    LOAD(PFNGLGETINTERNALFORMATIVPROC, format, "glGetInternalformativ");
    format(GL_RENDERBUFFER, GL_RGBA8, GL_NUM_SAMPLE_COUNTS, 1, &value);
    assert(value > 0);
    format(GL_RENDERBUFFER, GL_RGBA8, GL_SAMPLES, 1, &value);
    assert(value > 0);

    assert(has_extension(list, "GL_ARB_texture_storage"));
    {
        void (*tex_storage_1d)(GLenum, GLsizei, GLenum, GLsizei) = dlsym(library, "glTexStorage1D");
        LOAD(PFNGLTEXSTORAGE2DPROC, tex_storage_2d, "glTexStorage2D");
        LOAD(PFNGLGENTEXTURESPROC, gen_textures, "glGenTextures");
        LOAD(PFNGLBINDTEXTUREPROC, bind_texture, "glBindTexture");
        LOAD(PFNGLTEXSUBIMAGE2DPROC, tex_sub_image_2d, "glTexSubImage2D");
        LOAD(PFNGLDELETETEXTURESPROC, delete_textures, "glDeleteTextures");
        assert(tex_storage_1d);
        GLuint storage_tex[2] = {0};
        gen_textures(2, storage_tex);
        bind_texture(0x0DE0 /* GL_TEXTURE_1D */, storage_tex[0]);
        tex_storage_1d(0x0DE0, 2, GL_RGBA8, 4);
        assert(error() == GL_NO_ERROR);
        bind_texture(GL_TEXTURE_CUBE_MAP, storage_tex[1]);
        tex_storage_2d(GL_TEXTURE_CUBE_MAP, 3, GL_RGBA32F, 4, 4);
        assert(error() == GL_NO_ERROR);
        float cube_data[4 * 4 * 4] = {0};
        for (int face = 0; face < 6; face++) {
            for (int mip = 0; mip < 3; mip++) {
                int s = 4 >> mip;
                tex_sub_image_2d(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, mip, 0, 0, s, s, GL_RGBA, GL_FLOAT, cube_data);
                assert(error() == GL_NO_ERROR);
            }
        }
        delete_textures(2, storage_tex);
    }

    assert(has_extension(list, "GL_ARB_draw_buffers_blend"));
    LOAD(PFNGLBLENDFUNCIPROC, blend_func, "glBlendFunciARB");
    LOAD(PFNGLBLENDEQUATIONSEPARATEIPROC, blend_equation, "glBlendEquationSeparateiARB");
    LOAD(PFNGLGETINTEGERI_VPROC, get_indexed, "glGetIntegeri_v");
    blend_func(0, GL_ONE, GL_ZERO);
    blend_func(1, GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    blend_equation(1, GL_FUNC_REVERSE_SUBTRACT, GL_MAX);
    get_indexed(GL_BLEND_SRC_RGB, 0, &value);
    assert(value == GL_ONE);
    get_indexed(GL_BLEND_SRC_RGB, 1, &value);
    assert(value == GL_SRC_ALPHA);
    get_indexed(GL_BLEND_EQUATION_ALPHA, 1, &value);
    assert(value == GL_MAX);

    LOAD(PFNGLENABLEPROC, enable, "glEnable");
    LOAD(PFNGLISENABLEDPROC, enabled, "glIsEnabled");
    LOAD(PFNGLGETFLOATVPROC, get_float, "glGetFloatv");
    assert(has_extension(list, "GL_ARB_sample_shading"));
    LOAD(PFNGLMINSAMPLESHADINGPROC, sample_shading, "glMinSampleShadingARB");
    GLfloat fraction;
    enable(GL_SAMPLE_SHADING);
    sample_shading(0.5f);
    get_float(GL_MIN_SAMPLE_SHADING_VALUE, &fraction);
    assert(fraction == 0.5f && enabled(GL_SAMPLE_SHADING));
    LOAD(PFNGLCREATESHADERPROC, create_shader, "glCreateShader");
    LOAD(PFNGLSHADERSOURCEPROC, shader_source, "glShaderSource");
    LOAD(PFNGLCOMPILESHADERPROC, compile_shader, "glCompileShader");
    LOAD(PFNGLGETSHADERIVPROC, shader_info, "glGetShaderiv");
    LOAD(PFNGLDELETESHADERPROC, delete_shader, "glDeleteShader");
    const char* source = "#version 330\n#ifndef GL_ARB_sample_shading\n#error Missing sample shading\n#endif\n"
                         "#extension GL_ARB_sample_shading : require\n"
                         "out vec4 color;\nvoid main() { color = vec4(gl_SamplePosition, float(gl_SampleID), 1.0); }\n";
    GLuint shader = create_shader(GL_FRAGMENT_SHADER);
    shader_source(shader, 1, &source, NULL);
    compile_shader(shader);
    shader_info(shader, GL_COMPILE_STATUS, &value);
    assert(value == GL_TRUE);
    delete_shader(shader);

    assert(has_extension(list, "GL_ARB_ES2_compatibility"));
    LOAD(PFNGLGETSHADERPRECISIONFORMATPROC, precision_format, "glGetShaderPrecisionFormat");
    GLint range[2], precision;
    precision_format(GL_FRAGMENT_SHADER, GL_HIGH_FLOAT, range, &precision);
    assert(range[1] > 0 && precision > 0);
    get_integer(GL_NUM_SHADER_BINARY_FORMATS, &value);
    assert(value == 0);

    assert(has_extension(list, "GL_ARB_occlusion_query"));
    assert(has_extension(list, "GL_ARB_occlusion_query2"));
    const char* queryAliases[]={"glGenQueriesARB","glDeleteQueriesARB","glIsQueryARB",
        "glBeginQueryARB","glEndQueryARB","glGetQueryivARB",
        "glGetQueryObjectivARB","glGetQueryObjectuivARB"};
    for (unsigned i=0;i<sizeof(queryAliases)/sizeof(queryAliases[0]);++i)
        assert(dlsym(library,queryAliases[i]));
    LOAD(PFNGLGENQUERIESPROC, gen_queries, "glGenQueries");
    LOAD(PFNGLDELETEQUERIESPROC, delete_queries, "glDeleteQueries");
    LOAD(PFNGLBEGINQUERYPROC, begin, "glBeginQuery");
    LOAD(PFNGLENDQUERYPROC, end, "glEndQuery");
    LOAD(PFNGLGETQUERYIVPROC, query_info, "glGetQueryiv");
    LOAD(PFNGLGETQUERYOBJECTUIVPROC, get_query, "glGetQueryObjectuiv");
    GLuint id;
    gen_queries(1, &id);
    begin(GL_ANY_SAMPLES_PASSED, id);
    end(GL_ANY_SAMPLES_PASSED);
    GLuint result = 1;
    get_query(id, GL_QUERY_RESULT, &result);
    assert(result == 0);
    query_info(GL_ANY_SAMPLES_PASSED, GL_QUERY_COUNTER_BITS_DESKTOP, &value);
    assert(value == 1);
    delete_queries(1, &id);
    gen_queries(1, &id);
    begin(0x8914, id); /* Desktop GL_SAMPLES_PASSED; zero-bit counter precision. */
    query_info(0x8914, GL_CURRENT_QUERY, &value);assert(value==(GLint)id);
    end(0x8914);
    query_info(0x8914, GL_QUERY_COUNTER_BITS_DESKTOP, &value);assert(value==0);
    get_query(id,GL_QUERY_RESULT,&result);assert(result==0);
    delete_queries(1,&id);
    assert(error() == GL_NO_ERROR);

    if (has_extension(list, "GL_ARB_buffer_storage")) {
        fprintf(stderr, "Testing native buffer storage\n");
        LOAD(BufferStorage, storage, "glBufferStorageEXT");
        LOAD(PFNGLGENBUFFERSPROC, gen_buffers, "glGenBuffers");
        LOAD(PFNGLBINDBUFFERPROC, bind_buffer, "glBindBuffer");
        LOAD(PFNGLBUFFERDATAPROC, replace_buffer, "glBufferData");
        LOAD(PFNGLBUFFERSUBDATAPROC, update_buffer, "glBufferSubData");
        LOAD(PFNGLGETBUFFERPARAMETERIVPROC, buffer_info, "glGetBufferParameteriv");
        LOAD(PFNGLMAPBUFFERRANGEPROC, map_buffer, "glMapBufferRange");
        LOAD(PFNGLUNMAPBUFFERPROC, unmap_buffer, "glUnmapBuffer");
        LOAD(PFNGLDELETEBUFFERSPROC, delete_buffers, "glDeleteBuffers");
        GLuint initial = 9, updated = 23;
        gen_buffers(1, &id);
        bind_buffer(GL_ARRAY_BUFFER, id);
        storage(GL_ARRAY_BUFFER, sizeof(initial), &initial, GL_DYNAMIC_STORAGE_BIT_DESKTOP | GL_MAP_READ_BIT);
        buffer_info(GL_ARRAY_BUFFER, GL_BUFFER_IMMUTABLE_STORAGE_DESKTOP, &value);
        assert(value == GL_TRUE && error() == GL_NO_ERROR);
        replace_buffer(GL_ARRAY_BUFFER, 0, NULL, GL_STATIC_DRAW);
        assert(error() == GL_INVALID_OPERATION);
        update_buffer(GL_ARRAY_BUFFER, 0, sizeof(updated), &updated);
        GLuint* data = map_buffer(GL_ARRAY_BUFFER, 0, sizeof(updated), GL_MAP_READ_BIT);
        assert(data && *data == updated);
        assert(unmap_buffer(GL_ARRAY_BUFFER));
        delete_buffers(1, &id);
        LOAD(GetBufferSubData, read_buffer, "glGetBufferSubData");
        gen_buffers(1, &id);
        bind_buffer(GL_ARRAY_BUFFER, id);
        storage(GL_ARRAY_BUFFER, sizeof(initial), &initial, 0);
        GLuint copied = 0;
        read_buffer(GL_ARRAY_BUFFER, 0, sizeof(copied), &copied);
        assert(copied == initial);
        delete_buffers(1, &id);
    }

    if (has_extension(list, "GL_ARB_timer_query")) {
        fprintf(stderr, "Testing native timer query\n");
        /* BFG's first splash: exact extension token, ARB query entry points,
           native TIME_ELAPSED, then 64-bit EXT result fallback. */
        assert(strstr(list,"GL_ARB_occlusion_query"));
        assert(has_extension(list,"GL_ARB_occlusion_query"));
        LOAD(PFNGLGENQUERIESPROC, gen_arb, "glGenQueriesARB");
        LOAD(PFNGLBEGINQUERYPROC, begin_arb, "glBeginQueryARB");
        LOAD(PFNGLENDQUERYPROC, end_arb, "glEndQueryARB");
        LOAD(PFNGLDELETEQUERIESPROC, delete_arb, "glDeleteQueriesARB");
        LOAD(PFNGLFLUSHPROC, flush_bfg, "glFlush");
        LOAD(PFNGLCLEARPROC, clear_bfg, "glClear");
        LOAD(GetQueryObject64, result_bfg, "glGetQueryObjectui64vEXT");
        GLuint bfgQuery;gen_arb(1,&bfgQuery);
        begin_arb(0x88bf,bfgQuery); /* GL_TIME_ELAPSED */
        clear_bfg(GL_COLOR_BUFFER_BIT);
        end_arb(0x88bf);flush_bfg();
        GLuint64 elapsed_bfg=0;
        result_bfg(bfgQuery,GL_QUERY_RESULT,&elapsed_bfg);
        delete_arb(1,&bfgQuery);
        assert(error()==GL_NO_ERROR);
        LOAD(QueryCounter, counter, "glQueryCounter");
        LOAD(GetQueryObject64, query64, "glGetQueryObjectui64vEXT");
        LOAD(GetQueryObject64, query64_arb, "glGetQueryObjectui64vARB");
        query_info(GL_TIMESTAMP_DESKTOP, GL_QUERY_COUNTER_BITS_DESKTOP, &value);
        if (value > 0) {
            GLuint queries[2];
            gen_queries(2, queries);
            counter(queries[0], GL_TIMESTAMP_DESKTOP);
            counter(queries[1], GL_TIMESTAMP_DESKTOP);
            GLuint64 start, finish;
            query64(queries[0], GL_QUERY_RESULT, &start);
            query64(queries[1], GL_QUERY_RESULT, &finish);
            GLuint64 alias_result;
            query64_arb(queries[1], GL_QUERY_RESULT, &alias_result);
            assert(alias_result == finish);
            assert(finish >= start);
            delete_queries(2, queries);
        }
    }

    if (has_extension(list, "GL_ARB_depth_clamp")) {
        enable(GL_DEPTH_CLAMP_DESKTOP);
        assert(enabled(GL_DEPTH_CLAMP_DESKTOP));
    }
    LOAD(PFNGLGENTEXTURESPROC, gen_textures, "glGenTextures");
    LOAD(PFNGLBINDTEXTUREPROC, bind_texture, "glBindTexture");
    LOAD(PFNGLTEXPARAMETERIVPROC, parameter_iv, "glTexParameteriv");
    LOAD(PFNGLGETTEXPARAMETERIVPROC, texture_info_iv, "glGetTexParameteriv");
    LOAD(PFNGLDELETETEXTURESPROC, delete_textures, "glDeleteTextures");
    gen_textures(1, &id);
    bind_texture(GL_TEXTURE_2D, id);
    const GLenum swizzle_rgba = 0x8e46;
    GLint swizzle[4] = {GL_BLUE, GL_GREEN, GL_RED, GL_ONE}, returned[4];
    parameter_iv(GL_TEXTURE_2D, swizzle_rgba, swizzle);
    texture_info_iv(GL_TEXTURE_2D, swizzle_rgba, returned);
    assert(memcmp(swizzle, returned, sizeof(swizzle)) == 0);
    if (has_extension(list, "GL_ARB_texture_border_clamp")) {
        LOAD(PFNGLTEXPARAMETERIPROC, parameter, "glTexParameteri");
        LOAD(PFNGLTEXPARAMETERFVPROC, parameter_vec, "glTexParameterfv");
        LOAD(PFNGLGETTEXPARAMETERFVPROC, texture_info, "glGetTexParameterfv");
        GLfloat border[4] = {1, 0, 0, 1}, queried[4];
        parameter(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER_DESKTOP);
        parameter_vec(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR_DESKTOP, border);
        texture_info(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR_DESKTOP, queried);
        assert(memcmp(border, queried, sizeof(border)) == 0);
    }
    delete_textures(1, &id);
    assert(error() == GL_NO_ERROR);
    gd_context_destroy(context);
    assert(gd_context_release());
    assert(gd_runtime_shutdown());
    return 0;
}
