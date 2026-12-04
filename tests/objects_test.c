#include "direct.h"
#include <GLES3/gl32.h>
#include <assert.h>
#include <dlfcn.h>
#include <stdio.h>
#include <string.h>
#define LOAD(type,var,name) type var=(type)dlsym(gl,name);assert(var)
static void pixel(PFNGLREADPIXELSPROC read,int r,int g,int b){unsigned char p[4];read(16,12,1,1,GL_RGBA,GL_UNSIGNED_BYTE,p);if(p[0]!=r||p[1]!=g||p[2]!=b)fprintf(stderr,"pixel %u %u %u, expected %d %d %d\n",p[0],p[1],p[2],r,g,b);assert(p[0]==r&&p[1]==g&&p[2]==b);}
int main(int argc,char** argv){
    assert(argc==2);void* gl=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);assert(gl);
    LOAD(PFNGLCLEARCOLORPROC,color,"glClearColor");LOAD(PFNGLCLEARPROC,clear,"glClear");LOAD(PFNGLREADPIXELSPROC,read,"glReadPixels");
    LOAD(PFNGLGENBUFFERSPROC,gen_buffer,"glGenBuffers");LOAD(PFNGLBINDBUFFERPROC,bind_buffer,"glBindBuffer");LOAD(PFNGLBUFFERDATAPROC,buffer_data,"glBufferData");LOAD(PFNGLDELETEBUFFERSPROC,delete_buffers,"glDeleteBuffers");
    LOAD(PFNGLGETERRORPROC,error,"glGetError");LOAD(PFNGLGENTEXTURESPROC,gen_texture,"glGenTextures");LOAD(PFNGLBINDTEXTUREPROC,bind_texture,"glBindTexture");
    LOAD(PFNGLTEXIMAGE2DPROC,image,"glTexImage2D");LOAD(PFNGLTEXPARAMETERIPROC,parameter,"glTexParameteri");LOAD(PFNGLDELETETEXTURESPROC,delete_textures,"glDeleteTextures");
    LOAD(PFNGLGENFRAMEBUFFERSPROC,gen_fb,"glGenFramebuffers");LOAD(PFNGLBINDFRAMEBUFFERPROC,bind_fb,"glBindFramebuffer");LOAD(PFNGLFRAMEBUFFERTEXTURE2DPROC,attach_texture,"glFramebufferTexture2D");LOAD(PFNGLCHECKFRAMEBUFFERSTATUSPROC,check_fb,"glCheckFramebufferStatus");LOAD(PFNGLDELETEFRAMEBUFFERSPROC,delete_fb,"glDeleteFramebuffers");
    LOAD(PFNGLFRAMEBUFFERTEXTUREPROC,attach_whole,"glFramebufferTexture");
    LOAD(PFNGLDRAWARRAYSPROC,draw_arrays,"glDrawArrays");LOAD(PFNGLDRAWELEMENTSPROC,draw_elements,"glDrawElements");
    LOAD(PFNGLENABLEPROC,enable,"glEnable");LOAD(PFNGLDISABLEPROC,disable,"glDisable");LOAD(PFNGLVIEWPORTPROC,viewport,"glViewport");
    void (*vertex_pointer)(GLint,GLenum,GLsizei,const void*)=dlsym(gl,"glVertexPointer");
    void (*enable_client)(GLenum)=dlsym(gl,"glEnableClientState");void (*disable_client)(GLenum)=dlsym(gl,"glDisableClientState");
    void (*color3)(GLfloat,GLfloat,GLfloat)=dlsym(gl,"glColor3f");
    void (*get_buffer)(GLenum,GLintptr,GLsizeiptr,void*)=dlsym(gl,"glGetBufferSubData");
    void (*get_tex)(GLenum,GLint,GLenum,GLenum,void*)=dlsym(gl,"glGetTexImage");
    GDContext* ctx=gd_context_create(32,32,NULL);assert(ctx&&gd_context_make_current(ctx));viewport(0,0,32,32);
    {
        void (*named_blit)(GLuint,GLuint,GLint,GLint,GLint,GLint,GLint,GLint,GLint,GLint,GLbitfield,GLenum)=dlsym(gl,"glBlitNamedFramebuffer");assert(named_blit);
        void (*(*lookup)(const unsigned char*))(void)=dlsym(gl,"glXGetProcAddressARB");assert(lookup);
        assert(lookup((const unsigned char*)"glBlitNamedFramebuffer")== (void (*)(void))named_blit);
        LOAD(PFNGLGETINTEGERVPROC,bindings,"glGetIntegerv");
        GLuint targets[2],images[2];gen_fb(2,targets);gen_texture(2,images);
        for(unsigned i=0;i<2;i++){bind_texture(GL_TEXTURE_2D,images[i]);image(GL_TEXTURE_2D,0,GL_RGBA8,32,32,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
            bind_fb(GL_FRAMEBUFFER,targets[i]);attach_texture(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,images[i],0);assert(check_fb(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
            color(i?0:1,0,i?1:0,1);clear(GL_COLOR_BUFFER_BIT);}
        bind_fb(GL_READ_FRAMEBUFFER,targets[1]);bind_fb(GL_DRAW_FRAMEBUFFER,targets[0]);
        named_blit(targets[0],targets[1],0,0,32,32,0,0,32,32,GL_COLOR_BUFFER_BIT,GL_NEAREST);
        GLint value;bindings(GL_READ_FRAMEBUFFER_BINDING,&value);assert(value==(GLint)targets[1]);
        bindings(GL_DRAW_FRAMEBUFFER_BINDING,&value);assert(value==(GLint)targets[0]);pixel(read,255,0,0);assert(!error());
        named_blit(0xffffffff,targets[1],0,0,32,32,0,0,32,32,GL_COLOR_BUFFER_BIT,GL_NEAREST);assert(error()==GL_INVALID_OPERATION);
        bindings(GL_READ_FRAMEBUFFER_BINDING,&value);assert(value==(GLint)targets[1]);
        named_blit(targets[0],0,0,0,32,32,0,0,32,32,GL_COLOR_BUFFER_BIT,GL_NEAREST);
        bind_fb(GL_FRAMEBUFFER,0);pixel(read,255,0,0);assert(!error());
        delete_fb(2,targets);delete_textures(2,images);
    }
    /* Desktop texture enable queries must not escape to GLES. */
    LOAD(PFNGLGETINTEGERVPROC,get_integer,"glGetIntegerv");
    LOAD(PFNGLGETBOOLEANVPROC,get_boolean,"glGetBooleanv");
    LOAD(PFNGLGETFLOATVPROC,get_float,"glGetFloatv");
    for (int enabled=0; enabled<2; ++enabled) {
        if(enabled)enable(GL_TEXTURE_2D);else disable(GL_TEXTURE_2D);
        GLint iv=-1;GLboolean bv=99;GLfloat fv=-1;
        get_integer(GL_TEXTURE_2D,&iv);get_boolean(GL_TEXTURE_2D,&bv);get_float(GL_TEXTURE_2D,&fv);
        assert(iv==enabled&&bv==enabled&&fv==enabled&&!error());
    }
    disable(GL_TEXTURE_2D);
    GLuint cubeProbe;gen_texture(1,&cubeProbe);bind_texture(GL_TEXTURE_CUBE_MAP,cubeProbe);
    /* Numeric RGB is legal desktop GL and triggers the alpha swizzle. */
    const unsigned char cubePixel[4]={255,0,0,255};
    for(int face=0;face<6;face++) {
        image(GL_TEXTURE_CUBE_MAP_POSITIVE_X+face,0,3,1,1,0,GL_RGB,GL_UNSIGNED_BYTE,cubePixel);
        assert(!error());
    }
    delete_textures(1,&cubeProbe);
    void (*gen_arb)(GLsizei,GLuint*)=dlsym(gl,"glGenProgramsARB");
    void (*bind_arb)(GLenum,GLuint)=dlsym(gl,"glBindProgramARB");
    void (*source_arb)(GLenum,GLenum,GLsizei,const void*)=dlsym(gl,"glProgramStringARB");
    void (*delete_arb)(GLsizei,const GLuint*)=dlsym(gl,"glDeleteProgramsARB");
    assert(gen_arb&&bind_arb&&source_arb&&delete_arb);
    GLuint assembly[3];gen_arb(3,assembly);
    const char vp[]="!!ARBvp1.0\nMOV result.position, vertex.position;\nEND\n";
    const char fp[]="!!ARBfp1.0\nPARAM c0 = program.local[7];\nPARAM c1 = program.local[8];\nADD result.color, c0, c1;\nEND\n";
    bind_arb(0x8620,assembly[0]);source_arb(0x8620,0x8875,sizeof(vp)-1,vp);
    bind_arb(0x8804,assembly[1]);source_arb(0x8804,0x8875,sizeof(fp)-1,fp);
    void (*local_batch)(GLenum,GLuint,GLsizei,const GLfloat*)=
        dlsym(gl,"glProgramLocalParameters4fvEXT");
    assert(local_batch);
    const GLfloat locals[]={.25f,0,0,.5f,.75f,0,0,.5f};
    local_batch(0x8804,7,2,locals);assert(!error());
    local_batch(0x8804,7,-1,locals);assert(error()==GL_INVALID_VALUE);
    local_batch(0x8804,255,2,locals);assert(error()==GL_INVALID_VALUE);
    local_batch(0xdead,7,2,locals);assert(error()==GL_INVALID_ENUM);
    enable(0x8620);enable(0x8804);
    const GLfloat arbVertices[]={-1,-1,1,-1,0,1};
    enable_client(0x8074);vertex_pointer(2,GL_FLOAT,0,arbVertices);
    draw_arrays(GL_TRIANGLES,0,3);pixel(read,255,0,0);assert(!error());
    const GLfloat greenLocals[]={0,.25f,0,.5f,0,.75f,0,.5f};
    local_batch(0x8804,7,2,greenLocals);
    draw_arrays(GL_TRIANGLES,0,3);pixel(read,0,255,0);assert(!error());
    /* Environment scalars use the same PARAM initializer syntax. */
    const char envFp[]="!!ARBfp1.0\nPARAM c0 = program.local[7];\nPARAM c1 = program.env[8];\nADD result.color, c0, c1;\nEND\n";
    bind_arb(0x8804,assembly[2]);source_arb(0x8804,0x8875,sizeof(envFp)-1,envFp);
    void (*env_arb)(GLenum,GLuint,GLfloat,GLfloat,GLfloat,GLfloat)=
        dlsym(gl,"glProgramEnvParameter4fARB");assert(env_arb);
    local_batch(0x8804,7,2,greenLocals);
    env_arb(0x8804,8,0,.75f,0,.5f);
    draw_arrays(GL_TRIANGLES,0,3);pixel(read,0,255,0);assert(!error());
    {
        void (*get_local)(GLenum,GLuint,GLfloat*)=dlsym(gl,"glGetProgramLocalParameterfvARB");
        void (*get_local_d)(GLenum,GLuint,double*)=dlsym(gl,"glGetProgramLocalParameterdvARB");
        void (*get_env)(GLenum,GLuint,GLfloat*)=dlsym(gl,"glGetProgramEnvParameterfvARB");
        void (*get_env_d)(GLenum,GLuint,double*)=dlsym(gl,"glGetProgramEnvParameterdvARB");
        void (*get_string)(GLenum,GLenum,void*)=dlsym(gl,"glGetProgramStringARB");
        void (*get_program)(GLenum,GLenum,GLint*)=dlsym(gl,"glGetProgramivARB");
        assert(get_local&&get_local_d&&get_env&&get_env_d&&get_string&&get_program);
        GLfloat v[4];double d[4];get_local(0x8804,7,v);assert(v[1]==.25f&&v[3]==.5f);
        get_local_d(0x8804,7,d);assert(d[1]==.25&&d[3]==.5);
        void (*env_batch)(GLenum,GLuint,GLsizei,const GLfloat*)=dlsym(gl,"glProgramEnvParameters4fvEXT");assert(env_batch);
        env_batch(0x8804,254,2,greenLocals);get_env(0x8804,255,v);assert(v[1]==.75f);
        env_batch(0x8804,255,2,locals);assert(error()==GL_INVALID_VALUE);
        get_env(0x8804,255,v);assert(v[1]==.75f&&v[0]==0);
        env_batch(0x8804,0,-1,locals);assert(error()==GL_INVALID_VALUE);
        env_batch(0xdead,0,1,locals);assert(error()==GL_INVALID_ENUM);
        get_env(0x8804,8,v);assert(v[1]==.75f);get_env_d(0x8804,8,d);assert(d[1]==.75);
        get_local(0x8804,255,v);assert(v[0]==0&&v[1]==0&&v[2]==0&&v[3]==0);
        get_local(0x8804,256,v);assert(error()==GL_INVALID_VALUE);
        get_env(0xdead,0,v);assert(error()==GL_INVALID_ENUM);
        GLint length;get_program(0x8804,0x8627,&length);assert(length==sizeof(envFp)-1);
        char copy[sizeof(envFp)+1];memset(copy,0x55,sizeof(copy));get_string(0x8804,0x8628,copy);
        assert(!memcmp(copy,envFp,sizeof(envFp)-1)&&copy[sizeof(envFp)-1]==0x55);
        get_string(0x8804,0xdead,copy);assert(error()==GL_INVALID_ENUM);
        /* Environment values are context-local, local values belong to programs. */
        GDContext* second=gd_context_create(32,32,ctx);assert(second&&gd_context_make_current(second));
        get_env(0x8804,8,v);assert(v[1]==0);env_arb(0x8804,8,0,0,1,1);
        assert(gd_context_make_current(ctx));get_env(0x8804,8,v);assert(v[1]==.75f&&v[2]==0);
        gd_context_destroy(second);
        GLuint fresh;gen_arb(1,&fresh);bind_arb(0x8804,fresh);
        get_local(0x8804,7,v);assert(v[1]==0);
        local_batch(0x8804,7,2,greenLocals); /* Set before source upload. */
        source_arb(0x8804,0x8875,sizeof(envFp)-1,envFp);
        draw_arrays(GL_TRIANGLES,0,3);pixel(read,0,255,0);assert(!error());
        bind_arb(0x8804,assembly[2]);get_local(0x8804,7,v);assert(v[1]==.25f);delete_arb(1,&fresh);
    }
    disable(0x8620);disable(0x8804);disable_client(0x8074);
    bind_arb(0x8620,0);bind_arb(0x8804,0);delete_arb(3,assembly);
    /* WineD3D's PBO check uses BGRA packed 8888 reversed for both upload
       and readback. Compare every component, including non-opaque alpha. */
    GLuint probeTexture, probePbo;
    gen_texture(1,&probeTexture);bind_texture(GL_TEXTURE_2D,probeTexture);
    parameter(GL_TEXTURE_2D,GL_TEXTURE_MAX_LEVEL,0);
    const GLuint pattern[4]={0x12345678,0x80ff00aa,0x4000ff55,0xffabcdef};
    image(GL_TEXTURE_2D,0,GL_RGBA8,2,2,0,0x80e1,0x8367,NULL);
    gen_buffer(1,&probePbo);bind_buffer(GL_PIXEL_UNPACK_BUFFER,probePbo);
    buffer_data(GL_PIXEL_UNPACK_BUFFER,sizeof(pattern),pattern,GL_STREAM_DRAW);
    LOAD(PFNGLTEXSUBIMAGE2DPROC,sub_image,"glTexSubImage2D");
    sub_image(GL_TEXTURE_2D,0,0,0,2,2,0x80e1,0x8367,NULL);
    bind_buffer(GL_PIXEL_UNPACK_BUFFER,0);
    GLuint check[4]={0};get_tex(GL_TEXTURE_2D,0,0x80e1,0x8367,check);
    assert(!error()&&!memcmp(check,pattern,sizeof(check)));
    /* Changing the source channel order must leave the storage and readback valid. */
    const unsigned char rgbaPixel[4]={23,51,197,255};
    sub_image(GL_TEXTURE_2D,0,1,1,1,1,GL_RGBA,GL_UNSIGNED_BYTE,rgbaPixel);
    get_tex(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,check);
    assert(!error()&&!memcmp((unsigned char*)check+12,rgbaPixel,4));

    delete_textures(1,&probeTexture);delete_buffers(1,&probePbo);
    GLfloat vertices[]={-1,-1,1,-1,0,1};
    enable_client(0x8074);vertex_pointer(2,GL_FLOAT,0,vertices);color3(1,0,0);draw_arrays(GL_TRIANGLES,0,3);pixel(read,255,0,0);
    GLfloat offset_vertices[]={99,99,99,99,-1,-1,1,-1,0,1};
    vertex_pointer(2,GL_FLOAT,0,offset_vertices);color3(0,1,0);draw_arrays(GL_TRIANGLES,2,3);pixel(read,0,255,0);
    /* Exercise non-zero streaming offsets, then wrap the initial 64 KiB store. */
    vertex_pointer(2,GL_FLOAT,0,vertices);
    for (int i=0; i<2800; ++i) draw_arrays(GL_TRIANGLES,0,3);
    pixel(read,0,255,0);assert(!error());
    GLfloat quad[]={-1,-1,1,-1,1,1,-1,1};
    vertex_pointer(2,GL_FLOAT,0,quad);
    color3(1,0,0);draw_arrays(0x0007,0,4);pixel(read,255,0,0);assert(!error());
    color3(0,1,0);draw_arrays(0x0009,0,4);pixel(read,0,255,0);assert(!error());
    vertex_pointer(2,GL_FLOAT,0,vertices);
    LOAD(PFNGLGENQUERIESPROC,gen_query,"glGenQueries");
    LOAD(PFNGLBEGINQUERYPROC,begin_query,"glBeginQuery");
    LOAD(PFNGLENDQUERYPROC,end_query,"glEndQuery");
    LOAD(PFNGLDELETEQUERIESPROC,delete_query,"glDeleteQueries");
    void (*begin_conditional)(GLuint,GLenum)=dlsym(gl,"glBeginConditionalRender");
    void (*end_conditional)(void)=dlsym(gl,"glEndConditionalRender");
    assert(begin_conditional&&end_conditional);
    GLuint query;gen_query(1,&query);
    begin_query(GL_ANY_SAMPLES_PASSED,query);end_query(GL_ANY_SAMPLES_PASSED);
    begin_conditional(query,0x8e13);
    color(0,0,1,1);clear(GL_COLOR_BUFFER_BIT);
    color3(1,0,0);draw_arrays(GL_TRIANGLES,0,3);
    end_conditional();pixel(read,0,255,0);assert(!error());
    begin_query(GL_ANY_SAMPLES_PASSED,query);draw_arrays(GL_TRIANGLES,0,3);end_query(GL_ANY_SAMPLES_PASSED);
    begin_conditional(query,0x8e13);color3(0,1,0);draw_arrays(GL_TRIANGLES,0,3);end_conditional();
    pixel(read,0,255,0);assert(!error());delete_query(1,&query);
    void (*restart_index)(GLuint)=dlsym(gl,"glPrimitiveRestartIndex");
    assert(restart_index);
    unsigned short restart_indices[]={0,1,2,7,0,1,2};
    restart_index(7);enable(0x8f9d);
    color3(1,0,0);draw_elements(GL_TRIANGLE_STRIP,7,GL_UNSIGNED_SHORT,restart_indices);
    pixel(read,255,0,0);assert(!error());disable(0x8f9d);
    color3(0,1,0);draw_arrays(GL_TRIANGLES,0,3);
    void (*secondary)(GLfloat,GLfloat,GLfloat)=dlsym(gl,"glSecondaryColor3f");
    void (*fogcoord)(GLfloat)=dlsym(gl,"glFogCoordf");
    void (*fogi)(GLenum,GLint)=dlsym(gl,"glFogi");
    void (*fogf)(GLenum,GLfloat)=dlsym(gl,"glFogf");
    void (*fogfv)(GLenum,const GLfloat*)=dlsym(gl,"glFogfv");
    assert(secondary&&fogcoord&&fogi&&fogf&&fogfv);
    enable(0x8458);color3(1,0,0);secondary(0,0,1);draw_arrays(GL_TRIANGLES,0,3);
    pixel(read,255,0,255);assert(!error());disable(0x8458);secondary(0,0,0);
    const GLfloat blue_fog[]={0,0,1,1};
    fogi(0x0b65,0x2601);fogf(0x0b63,0);fogf(0x0b64,1);fogfv(0x0b66,blue_fog);
    fogi(0x8450,0x8451);fogcoord(1);enable(0x0b60);draw_arrays(GL_TRIANGLES,0,3);
    pixel(read,0,0,255);assert(!error());disable(0x0b60);fogi(0x8450,0x8452);
    color3(0,1,0);draw_arrays(GL_TRIANGLES,0,3);
    void (*matrix_mode)(GLenum)=dlsym(gl,"glMatrixMode");
    void (*load_identity)(void)=dlsym(gl,"glLoadIdentity");
    void (*translate)(GLfloat,GLfloat,GLfloat)=dlsym(gl,"glTranslatef");
    assert(matrix_mode&&load_identity&&translate);
    matrix_mode(0x1700);load_identity();translate(4,0,0);color(0,0,0,1);clear(GL_COLOR_BUFFER_BIT);
    draw_arrays(GL_TRIANGLES,0,3);pixel(read,0,0,0);
    load_identity();draw_arrays(GL_TRIANGLES,0,3);pixel(read,0,255,0);assert(!error());
    void (*load_transpose)(const GLfloat*)=dlsym(gl,"glLoadTransposeMatrixf");
    assert(load_transpose);
    const GLfloat row_major[]={1,0,0,4,0,1,0,0,0,0,1,0,0,0,0,1};
    load_transpose(row_major);color(0,0,0,1);clear(GL_COLOR_BUFFER_BIT);
    draw_arrays(GL_TRIANGLES,0,3);pixel(read,0,0,0);
    load_identity();draw_arrays(GL_TRIANGLES,0,3);pixel(read,0,255,0);assert(!error());
    void (*begin)(GLenum)=dlsym(gl,"glBegin");
    void (*end)(void)=dlsym(gl,"glEnd");
    void (*array_element)(GLint)=dlsym(gl,"glArrayElementEXT");
    assert(begin&&end&&array_element);
    color3(0,0,1);begin(GL_TRIANGLES);array_element(0);array_element(1);array_element(2);end();
    pixel(read,0,0,255);assert(!error());
    GLuint vbo,ebo;gen_buffer(1,&vbo);gen_buffer(1,&ebo);
    bind_buffer(GL_ARRAY_BUFFER,vbo);buffer_data(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_STATIC_DRAW);vertex_pointer(2,GL_FLOAT,0,0);
    unsigned short indices[]={0,1,2};bind_buffer(GL_ELEMENT_ARRAY_BUFFER,ebo);buffer_data(GL_ELEMENT_ARRAY_BUFFER,sizeof(indices),indices,GL_STATIC_DRAW);
    color3(0,1,0);draw_elements(GL_TRIANGLES,3,GL_UNSIGNED_SHORT,0);pixel(read,0,255,0);
    GLfloat copied[6];get_buffer(GL_ARRAY_BUFFER,0,sizeof(copied),copied);for(int i=0;i<6;i++)assert(copied[i]==vertices[i]);
    disable_client(0x8074);bind_buffer(GL_ARRAY_BUFFER,0);bind_buffer(GL_ELEMENT_ARRAY_BUFFER,0);
    GLuint texture;gen_texture(1,&texture);bind_texture(GL_TEXTURE_2D,texture);parameter(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);parameter(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    image(GL_TEXTURE_2D,0,GL_RGBA8,32,32,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
    GLuint fb;gen_fb(1,&fb);bind_fb(GL_FRAMEBUFFER,fb);attach_whole(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,texture,0);assert(check_fb(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
    color(0,0,1,1);clear(GL_COLOR_BUFFER_BIT);pixel(read,0,0,255);
    GLuint pbo;gen_buffer(1,&pbo);bind_buffer(GL_PIXEL_PACK_BUFFER,pbo);buffer_data(GL_PIXEL_PACK_BUFFER,4,NULL,GL_STREAM_READ);read(16,12,1,1,GL_RGBA,GL_UNSIGNED_BYTE,0);
    unsigned char packed[4];get_buffer(GL_PIXEL_PACK_BUFFER,0,4,packed);assert(packed[2]==255);bind_buffer(GL_PIXEL_PACK_BUFFER,0);
    unsigned char texels[32*32*4];get_tex(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,texels);assert(texels[2]==255);
    LOAD(PFNGLPIXELSTOREIPROC,store,"glPixelStorei");
    /* Converted BGRA rows honor alignment, row length, skips and PBO offset. */
    unsigned char layout[64];memset(layout,0x5a,sizeof(layout));
    store(GL_PACK_ROW_LENGTH,3);store(GL_PACK_SKIP_ROWS,1);store(GL_PACK_SKIP_PIXELS,1);
    read(0,0,1,2,0x80e1,GL_UNSIGNED_BYTE,layout);
    assert(layout[15]==0x5a&&layout[16]==255&&layout[17]==0&&layout[18]==0&&layout[19]==255&&layout[20]==0x5a);
    assert(layout[28]==255&&layout[31]==255);
    bind_buffer(GL_PIXEL_PACK_BUFFER,pbo);buffer_data(GL_PIXEL_PACK_BUFFER,sizeof(layout),layout,GL_STREAM_READ);
    get_tex(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,0); /* Bounds checked by the native driver. */
    assert(error()==GL_INVALID_OPERATION);
    read(0,0,1,2,0x80e1,GL_UNSIGNED_BYTE,(void*)4);
    get_buffer(GL_PIXEL_PACK_BUFFER,0,sizeof(layout),layout);assert(layout[20]==255&&layout[23]==255&&layout[32]==255);
    bind_buffer(GL_PIXEL_PACK_BUFFER,0);store(GL_PACK_ROW_LENGTH,0);store(GL_PACK_SKIP_ROWS,0);store(GL_PACK_SKIP_PIXELS,0);
    buffer_data(GL_PIXEL_PACK_BUFFER,0,NULL,GL_STREAM_READ); /* No bound buffer: error semantics. */
    assert(error()==GL_INVALID_OPERATION);
    bind_fb(GL_FRAMEBUFFER,0);assert(!error());
    /* Core-style generic attributes and user GLSL, without legacy arrays. */
    LOAD(PFNGLCREATESHADERPROC,create_shader,"glCreateShader");LOAD(PFNGLSHADERSOURCEPROC,source,"glShaderSource");LOAD(PFNGLCOMPILESHADERPROC,compile,"glCompileShader");LOAD(PFNGLGETSHADERIVPROC,get_shader,"glGetShaderiv");
    LOAD(PFNGLCREATEPROGRAMPROC,create_program,"glCreateProgram");LOAD(PFNGLATTACHSHADERPROC,attach,"glAttachShader");LOAD(PFNGLLINKPROGRAMPROC,link,"glLinkProgram");LOAD(PFNGLGETPROGRAMIVPROC,get_program,"glGetProgramiv");LOAD(PFNGLUSEPROGRAMPROC,use,"glUseProgram");
    LOAD(PFNGLVERTEXATTRIBPOINTERPROC,attrib,"glVertexAttribPointer");LOAD(PFNGLENABLEVERTEXATTRIBARRAYPROC,enable_attrib,"glEnableVertexAttribArray");
    const char* vs="#version 330\nlayout(location=0) in vec2 p;\nvoid main(){gl_Position=vec4(p,0.0,1.0);}\n";
    const char* fs="#version 330\nout vec4 c;\nvoid main(){c=vec4(1.0,0.0,1.0,1.0);}\n";
    GLuint vert=create_shader(GL_VERTEX_SHADER),frag=create_shader(GL_FRAGMENT_SHADER);source(vert,1,&vs,NULL);source(frag,1,&fs,NULL);compile(vert);compile(frag);GLint status;get_shader(vert,GL_COMPILE_STATUS,&status);assert(status);get_shader(frag,GL_COMPILE_STATUS,&status);assert(status);
    GLuint program=create_program();attach(program,vert);attach(program,frag);link(program);get_program(program,GL_LINK_STATUS,&status);assert(status);use(program);
    bind_buffer(GL_ARRAY_BUFFER,vbo);attrib(0,2,GL_FLOAT,GL_FALSE,0,0);enable_attrib(0);bind_buffer(GL_ELEMENT_ARRAY_BUFFER,ebo);draw_elements(GL_TRIANGLES,3,GL_UNSIGNED_SHORT,0);pixel(read,255,0,255);
    bind_buffer(GL_ARRAY_BUFFER,0);attrib(0,2,GL_FLOAT,GL_FALSE,0,vertices);bind_buffer(GL_ELEMENT_ARRAY_BUFFER,0);draw_elements(GL_TRIANGLES,3,GL_UNSIGNED_SHORT,indices);pixel(read,255,0,255);
    assert(!error());
    const char* ivs="#version 330\nlayout(location=0) in ivec2 p;\nvoid main(){gl_Position=vec4(vec2(p),0.0,1.0);}\n";
    source(vert,1,&ivs,NULL);compile(vert);get_shader(vert,GL_COMPILE_STATUS,&status);assert(status);
    link(program);get_program(program,GL_LINK_STATUS,&status);assert(status);
    LOAD(PFNGLVERTEXATTRIBIPOINTERPROC,integer_attrib,"glVertexAttribIPointer");
    GLint ints[]={-1,-1,1,-1,0,1};integer_attrib(0,2,GL_INT,0,ints);draw_arrays(GL_TRIANGLES,0,3);pixel(read,255,0,255);
    assert(!error());use(0);
    enable_client(0x8074);vertex_pointer(2,GL_FLOAT,0,vertices);color3(1,1,1);enable(GL_TEXTURE_2D);
    void (*texcoord)(GLfloat,GLfloat)=dlsym(gl,"glTexCoord2f");texcoord(.5,.5);
    draw_arrays(GL_TRIANGLES,0,3);pixel(read,0,0,255);
    unsigned char bgra[]={0,0,255,255};image(GL_TEXTURE_2D,0,GL_RGBA8,1,1,0,0x80e1,GL_UNSIGNED_BYTE,bgra);
    draw_arrays(GL_TRIANGLES,0,3);pixel(read,255,0,0);
    /* BGRA 1555 via a PBO exercises desktop packed pixels and row skips. */
    const unsigned short packed_bgra[]={0,0,0,0,0x801f,0};
    bind_buffer(GL_PIXEL_UNPACK_BUFFER,pbo);
    buffer_data(GL_PIXEL_UNPACK_BUFFER,sizeof(packed_bgra),packed_bgra,GL_STREAM_DRAW);
    store(GL_UNPACK_ROW_LENGTH,4);store(GL_UNPACK_SKIP_ROWS,1);
    image(GL_TEXTURE_2D,0,GL_RGBA8,1,1,0,0x80e1,0x8366,0);
    store(GL_UNPACK_ROW_LENGTH,0);store(GL_UNPACK_SKIP_ROWS,0);bind_buffer(GL_PIXEL_UNPACK_BUFFER,0);
    draw_arrays(GL_TRIANGLES,0,3);pixel(read,0,0,255);assert(!error());
    /* A mutable DXT-requested atlas uploaded through TexImage has an RGBA
       compatibility backing. Never reinterpret its uncompressed RGBA bytes
       as BGRA, including multiple array layers and subsequent FBO copies. */
    {
        LOAD(PFNGLTEXIMAGE3DPROC,image3,"glTexImage3D");
        LOAD(PFNGLTEXSUBIMAGE3DPROC,sub3,"glTexSubImage3D");
        LOAD(PFNGLFRAMEBUFFERTEXTURELAYERPROC,layer,"glFramebufferTextureLayer");
        LOAD(PFNGLCOPYTEXSUBIMAGE3DPROC,copy3,"glCopyTexSubImage3D");
        GLuint atlas;gen_texture(1,&atlas);bind_texture(GL_TEXTURE_2D_ARRAY,atlas);
        parameter(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAX_LEVEL,1);
        unsigned char input[4*4*2*4];
        for(unsigned i=0;i<sizeof(input);i+=4){input[i]=37;input[i+1]=91;input[i+2]=203;input[i+3]=127;}
        image3(GL_TEXTURE_2D_ARRAY,0,0x83f3,4,4,2,0,GL_RGBA,GL_UNSIGNED_BYTE,input);
        image3(GL_TEXTURE_2D_ARRAY,1,GL_RGBA8,2,2,2,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
        bind_fb(GL_FRAMEBUFFER,fb);
        for(int z=0;z<2;z++) {
            layer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,atlas,0,z);assert(check_fb(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
            unsigned char q[4];read(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,q);
            assert(q[0]==37&&q[1]==91&&q[2]==203&&q[3]==127&&!error());
        }
        bind_texture(GL_TEXTURE_2D,texture);
        input[0]=19;input[1]=77;input[2]=151;input[3]=223;
        image(GL_TEXTURE_2D,0,0x83f3,4,4,0,GL_RGBA,GL_UNSIGNED_BYTE,input);
        attach_texture(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,texture,0);
        assert(check_fb(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
        copy3(GL_TEXTURE_2D_ARRAY,0,0,0,1,0,0,4,4);
        layer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,atlas,0,1);
        unsigned char q[4];read(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,q);
        assert(q[0]==19&&q[1]==77&&q[2]==151&&q[3]==223&&!error());
        /* PBO-offset BGRA array subimages obey row/image strides and all
           three skips, and restore the complete application unpack state. */
        unsigned char volume[128];memset(volume,0xa5,sizeof(volume));
        for(int z=0;z<2;z++)for(int y=0;y<2;y++)for(int x=0;x<2;x++){
            unsigned at=4+(z+1)*36+(y+1)*12+(x+1)*4;
            volume[at]=183;volume[at+1]=122;volume[at+2]=61;volume[at+3]=244;
        }
        bind_buffer(GL_PIXEL_UNPACK_BUFFER,pbo);buffer_data(GL_PIXEL_UNPACK_BUFFER,sizeof(volume),volume,GL_STREAM_DRAW);
        store(GL_UNPACK_ROW_LENGTH,3);store(GL_UNPACK_IMAGE_HEIGHT,3);
        store(GL_UNPACK_SKIP_PIXELS,1);store(GL_UNPACK_SKIP_ROWS,1);store(GL_UNPACK_SKIP_IMAGES,1);
        sub3(GL_TEXTURE_2D_ARRAY,1,0,0,0,2,2,2,0x80e1,0x8367,(void*)4);
        GLint saved;get_integer(GL_UNPACK_ROW_LENGTH,&saved);assert(saved==3);
        get_integer(GL_UNPACK_IMAGE_HEIGHT,&saved);assert(saved==3);
        get_integer(GL_UNPACK_SKIP_IMAGES,&saved);assert(saved==1);
        get_integer(GL_PIXEL_UNPACK_BUFFER_BINDING,&saved);assert(saved==(GLint)pbo);
        for(int z=0;z<2;z++){
            layer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,atlas,1,z);
            assert(check_fb(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
            read(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,q);
            assert(q[0]==61&&q[1]==122&&q[2]==183&&q[3]==244&&!error());
        }
        store(GL_UNPACK_ROW_LENGTH,0);store(GL_UNPACK_IMAGE_HEIGHT,0);
        store(GL_UNPACK_SKIP_PIXELS,0);store(GL_UNPACK_SKIP_ROWS,0);store(GL_UNPACK_SKIP_IMAGES,0);
        bind_buffer(GL_PIXEL_UNPACK_BUFFER,0);
        attach_texture(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,texture,0);
        bind_fb(GL_FRAMEBUFFER,0);bind_texture(GL_TEXTURE_2D_ARRAY,0);delete_textures(1,&atlas);
    }
    LOAD(PFNGLCOMPRESSEDTEXIMAGE2DPROC,compressed,"glCompressedTexImage2D");
    unsigned char dxt[]={0x00,0xf8,0,0,0,0,0,0};compressed(GL_TEXTURE_2D,0,0x83f1,4,4,0,8,dxt);
    draw_arrays(GL_TRIANGLES,0,3);pixel(read,255,0,0);disable(GL_TEXTURE_2D);disable_client(0x8074);
    /* Readback of a compressed mip must not compress the base-level extent
       into the smaller destination allocation. */
    unsigned char base_blocks[32];for(int i=0;i<4;i++)memcpy(base_blocks+i*8,dxt,8);
    compressed(GL_TEXTURE_2D,0,0x83f1,8,8,0,32,base_blocks);
    compressed(GL_TEXTURE_2D,1,0x83f1,4,4,0,8,dxt);
    void (*get_compressed)(GLenum,GLint,void*)=dlsym(gl,"glGetCompressedTexImage");assert(get_compressed);
    unsigned char mip_blocks[8];get_compressed(GL_TEXTURE_2D,1,mip_blocks);assert(!error());
    unsigned char large_blocks[(128/4)*(128/4)*8];
    for(size_t i=0;i<sizeof(large_blocks);i+=8)memcpy(large_blocks+i,dxt,8);
    compressed(GL_TEXTURE_2D,0,0x83f1,128,128,0,sizeof(large_blocks),large_blocks);
    enable_client(0x8074);enable(GL_TEXTURE_2D);draw_arrays(GL_TRIANGLES,0,3);pixel(read,255,0,0);
    disable(GL_TEXTURE_2D);disable_client(0x8074);assert(!error());
    assert(!error());delete_fb(1,&fb);delete_textures(1,&texture);delete_buffers(1,&vbo);delete_buffers(1,&ebo);delete_buffers(1,&pbo);
    gd_context_destroy(ctx);assert(gd_context_release());assert(gd_runtime_shutdown());return 0;
}
