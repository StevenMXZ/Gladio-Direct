#include "direct.h"
#include <GLES3/gl32.h>
#include <assert.h>
#include <dlfcn.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#define GL_TEXTURE_COMPRESSED_IMAGE_SIZE 0x86A0
#define LOAD(type,var,name) type var=(type)dlsym(lib,name);assert(var)
int main(int argc,char** argv) {
    assert(argc==2);void* lib=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);assert(lib);
    GDContext* ctx=gd_context_create(8,8,NULL);assert(ctx&&gd_context_make_current(ctx));
    LOAD(PFNGLGENTEXTURESPROC,gen,"glGenTextures");LOAD(PFNGLBINDTEXTUREPROC,bind,"glBindTexture");
    LOAD(PFNGLTEXIMAGE3DPROC,image,"glTexImage3D");LOAD(PFNGLCOMPRESSEDTEXSUBIMAGE3DPROC,sub,"glCompressedTexSubImage3D");
    LOAD(PFNGLTEXPARAMETERIPROC,param,"glTexParameteri");LOAD(PFNGLGETERRORPROC,error,"glGetError");
    LOAD(PFNGLGETTEXLEVELPARAMETERIVPROC,level_parameter,"glGetTexLevelParameteriv");
    LOAD(PFNGLGENBUFFERSPROC,gen_buffer,"glGenBuffers");LOAD(PFNGLBINDBUFFERPROC,bind_buffer,"glBindBuffer");
    LOAD(PFNGLBUFFERDATAPROC,data,"glBufferData");LOAD(PFNGLGETINTEGERVPROC,get,"glGetIntegerv");
    LOAD(PFNGLCREATESHADERPROC,create_shader,"glCreateShader");LOAD(PFNGLSHADERSOURCEPROC,source,"glShaderSource");
    LOAD(PFNGLCOMPILESHADERPROC,compile,"glCompileShader");LOAD(PFNGLGETSHADERIVPROC,shader_iv,"glGetShaderiv");
    LOAD(PFNGLCREATEPROGRAMPROC,create_program,"glCreateProgram");LOAD(PFNGLATTACHSHADERPROC,attach,"glAttachShader");
    LOAD(PFNGLLINKPROGRAMPROC,link,"glLinkProgram");LOAD(PFNGLGETPROGRAMIVPROC,program_iv,"glGetProgramiv");
    LOAD(PFNGLUSEPROGRAMPROC,use,"glUseProgram");LOAD(PFNGLGETUNIFORMLOCATIONPROC,location,"glGetUniformLocation");
    LOAD(PFNGLUNIFORM1FPROC,uniform,"glUniform1f");LOAD(PFNGLDRAWARRAYSPROC,draw,"glDrawArrays");
    LOAD(PFNGLREADPIXELSPROC,read,"glReadPixels");LOAD(PFNGLDELETETEXTURESPROC,delete_textures,"glDeleteTextures");
    LOAD(PFNGLDELETEBUFFERSPROC,delete_buffers,"glDeleteBuffers");
    LOAD(PFNGLGETSHADERINFOLOGPROC,shader_log,"glGetShaderInfoLog");
    void (*get_blocks)(GLenum,GLint,void*)=dlsym(lib,"glGetCompressedTexImage");assert(get_blocks);
    /* DXT5 opaque red and blue, one 4x4 block in each array layer. */
    const unsigned char blocks[32]={255,0,0,0,0,0,0,0,0,248,0,0,0,0,0,0,
                                   255,0,0,0,0,0,0,0,31,0,0,0,0,0,0,0};
    const unsigned char green[16]={255,0,0,0,0,0,0,0,224,7,0,0,0,0,0,0};
    GLuint texture;gen(1,&texture);bind(GL_TEXTURE_2D_ARRAY,texture);
    param(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    param(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAX_LEVEL,1);
    image(GL_TEXTURE_2D_ARRAY,0,0x83f3,4,4,2,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
    image(GL_TEXTURE_2D_ARRAY,1,0x83f3,2,2,2,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
    assert(!error());
    sub(GL_TEXTURE_2D_ARRAY,0,0,0,0,4,4,2,0x83f3,sizeof(blocks),blocks);
    GLenum result=error();
    if(result)fprintf(stderr,"TexImage3D -> CompressedTexSubImage3D error=0x%x\n",result);
    assert(result==GL_NO_ERROR);
    sub(GL_TEXTURE_2D_ARRAY,1,0,0,0,2,2,2,0x83f3,sizeof(blocks),blocks);assert(!error());
    GLint value=0;
    level_parameter(GL_TEXTURE_2D_ARRAY,0,GL_TEXTURE_COMPRESSED,&value);assert(value==GL_TRUE);
    level_parameter(GL_TEXTURE_2D_ARRAY,1,GL_TEXTURE_COMPRESSED_IMAGE_SIZE,&value);assert(value==32&&!error());
    const char* texts[]={"#version 150\nvoid main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);gl_Position=vec4(p*2.-1.,0,1);}",
        "#version 150\nuniform sampler2DArray bitmap_atlas;uniform float layer;uniform float mip;out vec4 color;\nvoid main(){color=textureLod(bitmap_atlas,vec3(.75,.75,layer),mip);}"};
    GLuint program=create_program();
    for(unsigned i=0;i<2;i++) {
        GLuint shader=create_shader(i?GL_FRAGMENT_SHADER:GL_VERTEX_SHADER);
        source(shader,1,&texts[i],NULL);compile(shader);shader_iv(shader,GL_COMPILE_STATUS,&value);
        if(!value){char log[2048];shader_log(shader,sizeof(log),NULL,log);fprintf(stderr,"%s\n",log);}
        assert(value);attach(program,shader);
    }
    link(program);program_iv(program,GL_LINK_STATUS,&value);assert(value);use(program);
    assert(location(program,"bitmap_atlas")>=0);
    GLint layer_location=location(program,"layer"),mip_location=location(program,"mip");
    for(int mip=0;mip<2;mip++)for(int layer=0;layer<2;layer++){
        uniform(layer_location,layer);uniform(mip_location,mip);draw(GL_TRIANGLES,0,3);
        unsigned char pixel[4];read(4,4,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
        assert(pixel[layer?2:0]==255&&pixel[1]==0&&pixel[layer?0:2]==0&&pixel[3]==255&&!error());
    }
    /* Update only layer one using a nonzero compressed PBO offset. */
    unsigned char pbo_data[24]={0};memcpy(pbo_data+8,green,16);
    GLuint pbo;gen_buffer(1,&pbo);bind_buffer(GL_PIXEL_UNPACK_BUFFER,pbo);
    data(GL_PIXEL_UNPACK_BUFFER,sizeof(pbo_data),pbo_data,GL_STREAM_DRAW);
    sub(GL_TEXTURE_2D_ARRAY,0,0,0,1,4,4,1,0x83f3,16,(void*)8);assert(!error());
    get(GL_PIXEL_UNPACK_BUFFER_BINDING,&value);assert(value==(GLint)pbo);
    bind_buffer(GL_PIXEL_UNPACK_BUFFER,0);
    uniform(layer_location,1);uniform(mip_location,0);draw(GL_TRIANGLES,0,3);
    unsigned char pixel[4];read(4,4,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
    assert(pixel[0]==0&&pixel[1]==255&&pixel[2]==0&&pixel[3]==255&&!error());
    unsigned char copy[32];get_blocks(GL_TEXTURE_2D_ARRAY,0,copy);
    assert(!memcmp(copy,blocks,16)&&!memcmp(copy+16,green,16)&&!error());
    get_blocks(GL_TEXTURE_2D_ARRAY,1,copy);assert(!memcmp(copy,blocks,32)&&!error());
    /* Partial rectangle in a larger mip, preserving untouched blocks.
       The driver-recovery test forces the native 3D upload to fail here. */
    GLuint larger;gen(1,&larger);bind(GL_TEXTURE_2D_ARRAY,larger);
    param(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    param(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAX_LEVEL,0);
    image(GL_TEXTURE_2D_ARRAY,0,0x83f3,8,8,2,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
    unsigned char full[128];
    for(int i=0;i<8;i++)memcpy(full+i*16,blocks,16);
    sub(GL_TEXTURE_2D_ARRAY,0,0,0,0,8,8,2,0x83f3,sizeof(full),full);assert(!error());
    sub(GL_TEXTURE_2D_ARRAY,0,4,4,1,4,4,1,0x83f3,16,green);assert(!error());
    unsigned char larger_copy[128];get_blocks(GL_TEXTURE_2D_ARRAY,0,larger_copy);
    memcpy(full+112,green,16);assert(!memcmp(larger_copy,full,sizeof(full))&&!error());
    uniform(layer_location,1);uniform(mip_location,0);draw(GL_TRIANGLES,0,3);
    read(4,4,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
    if(pixel[0]!=0||pixel[1]!=255||pixel[2]!=0||pixel[3]!=255)
        fprintf(stderr,"Partial compressed array sample: %u,%u,%u,%u\n",pixel[0],pixel[1],pixel[2],pixel[3]);
    assert(pixel[0]==0&&pixel[1]==255&&pixel[2]==0&&pixel[3]==255&&!error());
    uniform(layer_location,0);draw(GL_TRIANGLES,0,3);
    read(4,4,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
    assert(pixel[0]==255&&pixel[1]==0&&pixel[2]==0&&pixel[3]==255&&!error());
    delete_textures(1,&larger);
    /* Model the game's truncated four-level chain and nonzero offsets.
       Sample every actual mip and all layers on the native GPU, rather
       than relying on the frontend compressed-block shadow. */
    GLuint chain;gen(1,&chain);bind(GL_TEXTURE_2D_ARRAY,chain);
    param(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_NEAREST_MIPMAP_NEAREST);
    param(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAX_LEVEL,3);
    for(int mip=0;mip<4;mip++){
        int side=64>>mip;
        image(GL_TEXTURE_2D_ARRAY,mip,0x83f3,side,side,3,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
    }
    assert(!error());
    for(int mip=0;mip<4;mip++){
        int side=64>>mip,half=side/2;
        size_t bytes=(size_t)side*side*3,part=(size_t)half*half;
        unsigned char* red=malloc(bytes),*patch=malloc(part);
        assert(red&&patch);
        for(size_t i=0;i<bytes;i+=16)memcpy(red+i,blocks,16);
        for(size_t i=0;i<part;i+=16)memcpy(patch+i,green,16);
        sub(GL_TEXTURE_2D_ARRAY,mip,0,0,0,side,side,3,0x83f3,bytes,red);
        assert(!error());
        sub(GL_TEXTURE_2D_ARRAY,mip,half,half,2,half,half,1,0x83f3,part,patch);
        assert(!error());
        free(red);free(patch);
    }
    for(int mip=0;mip<4;mip++)for(int layer=0;layer<3;layer++){
        uniform(mip_location,mip);uniform(layer_location,layer);draw(GL_TRIANGLES,0,3);
        read(4,4,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
        assert(pixel[layer==2?1:0]==255&&pixel[layer==2?0:1]==0&&pixel[2]==0&&pixel[3]==255&&!error());
    }
    delete_textures(1,&chain);bind(GL_TEXTURE_2D_ARRAY,texture);
    /* Reject incompatible formats and misaligned updates without erasing data. */
    sub(GL_TEXTURE_2D_ARRAY,0,0,0,0,4,4,1,0x83f1,8,blocks);assert(error()==GL_INVALID_OPERATION);
    sub(GL_TEXTURE_2D_ARRAY,0,1,0,0,3,4,1,0x83f3,16,green);assert(error()==GL_INVALID_VALUE);
    /* Ordinary redefinition must remove the old compressed-level descriptor. */
    image(GL_TEXTURE_2D_ARRAY,0,GL_RGBA8,4,4,2,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
    level_parameter(GL_TEXTURE_2D_ARRAY,0,GL_TEXTURE_COMPRESSED,&value);assert(value==GL_FALSE&&!error());
    sub(GL_TEXTURE_2D_ARRAY,0,0,0,0,4,4,1,0x83f3,16,green);assert(error()==GL_INVALID_OPERATION);
    delete_textures(1,&texture);delete_buffers(1,&pbo);
    gd_context_destroy(ctx);assert(gd_context_release());assert(gd_runtime_shutdown());
    return 0;
}
