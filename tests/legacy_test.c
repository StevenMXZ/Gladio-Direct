#include "direct.h"
#include <GLES3/gl32.h>
#include <assert.h>
#include <dlfcn.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#define LOAD(type, var, name)                                                                                \
    type var = (type)dlsym(lib, name);                                                                       \
    assert(var)
static void pixel(PFNGLREADPIXELSPROC read, int r, int g, int b, int a) {
    unsigned char p[4];
    read(16, 16, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, p);
    if (abs(p[0] - r) > 2 || abs(p[1] - g) > 2 || abs(p[2] - b) > 2 || abs(p[3] - a) > 2) {
        fprintf(stderr, "legacy pixel %u %u %u %u expected %d %d %d %d\n", p[0], p[1], p[2], p[3], r, g, b,
                a);
        abort();
    }
}
int main(int argc, char **argv) {
    assert(argc == 2);
    void *lib = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
    assert(lib);
    LOAD(PFNGLDRAWELEMENTSPROC, draw, "glDrawElements");
    LOAD(PFNGLDRAWARRAYSPROC, draw_arrays, "glDrawArrays");
    LOAD(PFNGLREADPIXELSPROC, read, "glReadPixels");
    LOAD(PFNGLGENTEXTURESPROC, gen, "glGenTextures");
    LOAD(PFNGLBINDTEXTUREPROC, bind, "glBindTexture");
    LOAD(PFNGLTEXIMAGE2DPROC, image, "glTexImage2D");
    LOAD(PFNGLTEXPARAMETERIPROC, param, "glTexParameteri");
    LOAD(PFNGLACTIVETEXTUREPROC, active, "glActiveTexture");
    LOAD(PFNGLENABLEPROC, enable, "glEnable");
    LOAD(PFNGLDISABLEPROC, disable, "glDisable");
    LOAD(PFNGLGETERRORPROC, error, "glGetError");
    void (*client)(GLenum) = dlsym(lib, "glClientActiveTexture");
    void (*vertex)(GLint, GLenum, GLsizei, const void *) = dlsym(lib, "glVertexPointer");
    void (*color)(GLint, GLenum, GLsizei, const void *) = dlsym(lib, "glColorPointer");
    void (*texcoord)(GLint, GLenum, GLsizei, const void *) = dlsym(lib, "glTexCoordPointer");
    void (*enable_client)(GLenum) = dlsym(lib, "glEnableClientState");
    void (*env)(GLenum, GLenum, GLint) = dlsym(lib, "glTexEnvi");
    assert(client && vertex && color && texcoord && enable_client && env);
    GDContext *ctx = gd_context_create(32, 32, NULL);
    assert(ctx && gd_context_make_current(ctx));
    /* Video planes: allocation normalizes legacy formats; subsequent updates
       must use the same native channel layout, for client data and PBOs. */
    {
        LOAD(PFNGLTEXSUBIMAGE2DPROC, sub_video, "glTexSubImage2D");
        LOAD(PFNGLPIXELSTOREIPROC, store_video, "glPixelStorei");
        LOAD(PFNGLGENBUFFERSPROC, gen_video, "glGenBuffers");
        LOAD(PFNGLBINDBUFFERPROC, bind_video, "glBindBuffer");
        LOAD(PFNGLBUFFERDATAPROC, data_video, "glBufferData");
        void (*start_video)(GLenum)=dlsym(lib,"glBegin");
        void (*end_video)(void)=dlsym(lib,"glEnd");
        void (*vertex_video)(GLfloat,GLfloat)=dlsym(lib,"glVertex2f");
        void (*coord_video)(GLfloat,GLfloat)=dlsym(lib,"glTexCoord2f");
        assert(start_video&&end_video&&vertex_video&&coord_video);
        GLuint video, buffer;gen(1,&video);gen_video(1,&buffer);
        bind(GL_TEXTURE_2D,video);enable(GL_TEXTURE_2D);
        param(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
        param(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        env(0x2300,0x2200,0x1e01);store_video(GL_UNPACK_ALIGNMENT,1);
        const GLenum formats[]={0x1909,GL_ALPHA,0x190a};
        for(unsigned f=0;f<3;f++)for(unsigned level=0;level<2;level++) {
            param(GL_TEXTURE_2D,GL_TEXTURE_BASE_LEVEL,level);
            param(GL_TEXTURE_2D,GL_TEXTURE_MAX_LEVEL,level);
            image(GL_TEXTURE_2D,level,formats[f],1,1,0,formats[f],GL_UNSIGNED_BYTE,NULL);
            for(unsigned pbo=0;pbo<2;pbo++) {
                unsigned char bytes[]={0,0,0,pbo?160:64,pbo?192:128};
                if(pbo){bind_video(GL_PIXEL_UNPACK_BUFFER,buffer);data_video(GL_PIXEL_UNPACK_BUFFER,sizeof(bytes),bytes,GL_STREAM_DRAW);}
                sub_video(GL_TEXTURE_2D,level,0,0,1,1,formats[f],GL_UNSIGNED_BYTE,pbo?(void*)3:bytes+3);
                assert(!error());
                bind_video(GL_PIXEL_UNPACK_BUFFER,0);
                coord_video(.5f,.5f);start_video(GL_TRIANGLES);
                vertex_video(-1,-1);vertex_video(3,-1);vertex_video(-1,3);end_video();
                /* REPLACE with an alpha-only texture preserves incoming white RGB. */
                int luminance=f==1?255:bytes[3];
                pixel(read,luminance,luminance,luminance,f==0?255:f==1?bytes[3]:bytes[4]);
                assert(!error());
            }
        }
        void (*delete_video)(GLsizei,const GLuint*)=dlsym(lib,"glDeleteTextures");
        void (*delete_buffer_video)(GLsizei,const GLuint*)=dlsym(lib,"glDeleteBuffers");
        delete_video(1,&video);delete_buffer_video(1,&buffer);
        disable(GL_TEXTURE_2D);store_video(GL_UNPACK_ALIGNMENT,4);
    }
    struct Vertex {
        float pos[2], uv[2];
        unsigned char rgba[4];
    };
    struct Vertex *v = calloc(60003, sizeof(*v));
    assert(v);
    for (unsigned i = 60000; i < 60003; i++) {
        v[i].pos[0] = i == 60001 ? 3 : -1;
        v[i].pos[1] = i == 60002 ? 3 : -1;
        v[i].uv[0] = v[i].uv[1] = .5f;
        v[i].rgba[0] = 128;
        v[i].rgba[1] = 64;
        v[i].rgba[2] = 32;
        v[i].rgba[3] = 128;
    }
    vertex(2, GL_FLOAT, sizeof(*v), v[0].pos);
    enable_client(0x8074);
    color(4, GL_UNSIGNED_BYTE, sizeof(*v), v[0].rgba);
    enable_client(0x8076);
    GLuint textures[2];
    gen(2, textures);
    const unsigned char tex0[] = {128, 255, 64, 128}, tex1[] = {255, 128, 128};
    for (unsigned i = 0; i < 2; i++) {
        active(GL_TEXTURE0 + i);
        client(GL_TEXTURE0 + i);
        bind(GL_TEXTURE_2D, textures[i]);
        param(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        param(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        image(GL_TEXTURE_2D, 0, i ? GL_RGB8 : GL_RGBA8, 1, 1, 0, i ? GL_RGB : GL_RGBA, GL_UNSIGNED_BYTE,
              i ? tex1 : tex0);
        enable(GL_TEXTURE_2D);
        texcoord(2, GL_FLOAT, sizeof(*v), v[0].uv);
        enable_client(0x8078);
        env(0x2300, 0x2200, 0x2100); // TEXTURE_ENV, TEXTURE_ENV_MODE, MODULATE.
    }
    // Particle states are irrelevant to triangles and must preserve the fast path.
    enable(0x0b10);
    enable(0x8861);
    GLushort indices[] = {60000, 60001, 60002};
    draw(GL_TRIANGLES, 3, GL_UNSIGNED_SHORT, indices);
    pixel(read, 64, 32, 4, 64);
    assert(!error());
    env(0x2300, 0x2200, 0x8570); // COMBINE with the desktop default sources/operands.
    draw(GL_TRIANGLES, 3, GL_UNSIGNED_SHORT, indices);
    pixel(read, 64, 32, 4, 64);
    env(0x2300, 0x8573, 2); // RGB_SCALE: exercise the generic combine variant too.
    draw(GL_TRIANGLES, 3, GL_UNSIGNED_SHORT, indices);
    pixel(read, 128, 64, 8, 64);
    env(0x2300, 0x8573, 1);
    env(0x2300, 0x2200, 0x1e01); // REPLACE of RGB preserves incoming alpha.
    draw(GL_TRIANGLES, 3, GL_UNSIGNED_SHORT, indices);
    pixel(read, 255, 128, 128, 64);
    env(0x2300, 0x2200, 0x0104); // ADD clamps RGB at this stage.
    draw(GL_TRIANGLES, 3, GL_UNSIGNED_SHORT, indices);
    pixel(read, 255, 192, 136, 64);
    env(0x2300, 0x2200, 0x2100);
    active(GL_TEXTURE0);
    env(0x2300, 0x2200, 0x1e01);
    draw(GL_TRIANGLES, 3, GL_UNSIGNED_SHORT, indices);
    pixel(read, 128, 128, 32, 128);
    active(GL_TEXTURE0);
    disable(GL_TEXTURE_2D);
    draw(GL_TRIANGLES, 3, GL_UNSIGNED_SHORT, indices);
    pixel(read, 128, 32, 16, 128); // Only the lightmap unit remains enabled.
    enable(GL_TEXTURE_2D);
    // Reusing a client pointer does not permit reusing its previous contents.
    for (unsigned i = 60000; i < 60003; i++) {
        v[i].rgba[0] = 0;
        v[i].rgba[1] = 255;
        v[i].rgba[2] = 0;
        v[i].rgba[3] = 255;
    }
    active(GL_TEXTURE0);
    disable(GL_TEXTURE_2D);
    active(GL_TEXTURE1);
    disable(GL_TEXTURE_2D);
    for (unsigned i = 0; i < 2400; i++)
        draw(GL_TRIANGLES, 3, GL_UNSIGNED_SHORT, indices);
    pixel(read, 0, 255, 0, 255);
    assert(!error());
    // A sparse draw must gather vertices rather than upload the gaps between them.
    v[0] = v[60000];
    v[30000] = v[60001];
    GLushort sparse[] = {0, 30000, 60002};
    draw(GL_TRIANGLES, 3, GL_UNSIGNED_SHORT, sparse);
    pixel(read, 0, 255, 0, 255);
    assert(!error());
    // Separate attribute blocks must survive a stream wrap in the same draw.
    GLfloat positions[] = {-1, -1, 3, -1, -1, 3}, uv[] = {.5, .5, .5, .5, .5, .5};
    unsigned char colors[] = {255, 0, 0, 255, 255, 0, 0, 255, 255, 0, 0, 255};
    vertex(2, GL_FLOAT, 0, positions);
    color(4, GL_UNSIGNED_BYTE, 0, colors);
    for (unsigned unit = 0; unit < 2; unit++) {
        client(GL_TEXTURE0 + unit);
        texcoord(2, GL_FLOAT, 0, uv);
    }
    GLushort simple[] = {0, 1, 2};
    for (unsigned i = 0; i < 2000; i++)
        draw(GL_TRIANGLES, 3, GL_UNSIGNED_SHORT, simple);
    pixel(read, 255, 0, 0, 255);
    assert(!error());
    // Alternate the immutable quad EBO and client-index payloads, including
    // nonzero first and changed client contents at the same addresses.
    GLfloat quad_positions[] = {9,9, -1,-1, 1,-1, 1,1, -1,1};
    unsigned char quad_colors[] = {0,0,0,255, 0,255,0,255, 0,255,0,255, 0,255,0,255, 0,255,0,255};
    GLfloat quad_uv[10] = {0};
    vertex(2, GL_FLOAT, 0, quad_positions);
    color(4, GL_UNSIGNED_BYTE, 0, quad_colors);
    for (unsigned unit = 0; unit < 2; unit++) {
        client(GL_TEXTURE0 + unit);
        texcoord(2, GL_FLOAT, 0, quad_uv);
    }
    GLushort quad_triangle[] = {1, 2, 3, 1, 3, 4};
    for (unsigned i = 0; i < 16; ++i) {
        draw_arrays(0x0007, 1, 4); // GL_QUADS
        pixel(read, 0, 255, 0, 255);
        for (unsigned j = 1; j < 5; ++j) {
            quad_colors[j*4+1] = 0;
            quad_colors[j*4+2] = 255;
        }
        draw(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, quad_triangle);
        pixel(read, 0, 0, 255, 255);
        for (unsigned j = 1; j < 5; ++j) {
            quad_colors[j*4+1] = 255;
            quad_colors[j*4+2] = 0;
        }
        assert(!error());
    }
    /* Force a persistent page/ring wrap on real GLES, with no pointer
       changes between draws. The payload must be snapshotted at draw time. */
    if (getenv("GLADIO_TEST_PERSISTENT_WRAP")) {
        struct PaddedVertex {
            GLfloat pos[2];
            unsigned char rgba[4];
            unsigned char padding[1012];
        } padded[3] = {
            {.pos={-1,-1}}, {.pos={3,-1}}, {.pos={-1,3}}
        };
        void (*disable_client)(GLenum)=dlsym(lib,"glDisableClientState");
        assert(disable_client);
        for(unsigned unit=0;unit<2;unit++) {
            client(GL_TEXTURE0+unit);
            disable_client(0x8078);
        }
        vertex(2,GL_FLOAT,sizeof(padded[0]),padded[0].pos);
        color(4,GL_UNSIGNED_BYTE,sizeof(padded[0]),padded[0].rgba);
        for(unsigned i=0;i<1500;i++) {
            for(unsigned j=0;j<3;j++) {
                padded[j].rgba[0]=(i&1)?255:0;
                padded[j].rgba[1]=(i&1)?0:255;
                padded[j].rgba[2]=0;
                padded[j].rgba[3]=255;
            }
            draw(GL_TRIANGLES,3,GL_UNSIGNED_SHORT,simple);
            if(i%79==0 || i==1499) {
                pixel(read,(i&1)?255:0,(i&1)?0:255,0,255);
                assert(!error());
            }
        }
    }
    /* Lit client arrays must match the immediate path, and changing normals
       between draws must change the lighting without a pointer reset. */
    void (*normal_pointer)(GLenum,GLsizei,const void*)=dlsym(lib,"glNormalPointer");
    void (*lightfv)(GLenum,GLenum,const GLfloat*)=dlsym(lib,"glLightfv");
    void (*lightmodel)(GLenum,const GLfloat*)=dlsym(lib,"glLightModelfv");
    void (*materialfv)(GLenum,GLenum,const GLfloat*)=dlsym(lib,"glMaterialfv");
    void (*disable_client)(GLenum)=dlsym(lib,"glDisableClientState");
    void (*begin)(GLenum)=dlsym(lib,"glBegin");
    void (*end)(void)=dlsym(lib,"glEnd");
    void (*vertex3)(GLfloat,GLfloat,GLfloat)=dlsym(lib,"glVertex3f");
    void (*normal3)(GLfloat,GLfloat,GLfloat)=dlsym(lib,"glNormal3f");
    assert(normal_pointer&&lightfv&&lightmodel&&materialfv&&disable_client&&begin&&end&&vertex3&&normal3);
    for(unsigned unit=0;unit<2;unit++) {
        active(GL_TEXTURE0+unit);client(GL_TEXTURE0+unit);
        disable(GL_TEXTURE_2D);disable_client(0x8078);
    }
    disable_client(0x8076);disable(0x0b57); /* COLOR_ARRAY, COLOR_MATERIAL */
    struct LitVertex {GLfloat pos[3],normal[3];} lit[]={
        {{-1,-1,0},{0,0,1}},{{3,-1,0},{0,0,1}},{{-1,3,0},{0,0,1}}
    };
    vertex(3,GL_FLOAT,sizeof(lit[0]),lit[0].pos);
    normal_pointer(GL_FLOAT,sizeof(lit[0]),lit[0].normal);enable_client(0x8075);
    GLfloat zero[]={0,0,0,1},white[]={1,1,1,1},diffuse[]={.5f,.25f,.125f,1},position[]={0,0,1,0};
    lightmodel(0x0b53,zero);lightfv(0x4000,0x1201,white);lightfv(0x4000,0x1203,position);
    materialfv(0x0408,0x1201,diffuse);enable(0x0b50);enable(0x4000);
    draw_arrays(GL_TRIANGLES,0,3);pixel(read,128,64,32,255);assert(!error());
    begin(GL_TRIANGLES);normal3(0,0,1);
    for(int i=0;i<3;i++) vertex3(lit[i].pos[0],lit[i].pos[1],lit[i].pos[2]);
    end();pixel(read,128,64,32,255);assert(!error());
    for(int i=0;i<3;i++) lit[i].normal[2]=-1;
    draw_arrays(GL_TRIANGLES,0,3);pixel(read,0,0,0,255);assert(!error());
    /* Generated coordinates and projective Q must affect actual texel lookup. */
    void (*geni)(GLenum,GLenum,GLint)=dlsym(lib,"glTexGeni");
    void (*genfv)(GLenum,GLenum,const GLfloat*)=dlsym(lib,"glTexGenfv");
    void (*getgen)(GLenum,GLenum,GLfloat*)=dlsym(lib,"glGetTexGenfv");
    void (*coord4)(GLfloat,GLfloat,GLfloat,GLfloat)=dlsym(lib,"glTexCoord4f");
    void (*matrix_mode)(GLenum)=dlsym(lib,"glMatrixMode");
    void (*load_matrix)(const GLfloat*)=dlsym(lib,"glLoadMatrixf");
    void (*push_attrib)(GLbitfield)=dlsym(lib,"glPushAttrib");
    void (*pop_attrib)(void)=dlsym(lib,"glPopAttrib");
    assert(geni&&genfv&&getgen&&coord4&&matrix_mode&&load_matrix&&push_attrib&&pop_attrib);
    disable(0x0b50);disable_client(0x8075);
    active(GL_TEXTURE0);client(GL_TEXTURE0);bind(GL_TEXTURE_2D,textures[0]);
    const unsigned char texgen_pixels[]={255,0,0,255,0,255,0,255};
    image(GL_TEXTURE_2D,0,GL_RGBA8,2,1,0,GL_RGBA,GL_UNSIGNED_BYTE,texgen_pixels);
    param(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);enable(GL_TEXTURE_2D);
    env(0x2300,0x2200,0x1e01); /* REPLACE */
    coord4(.25f,.5f,0,1);disable_client(0x8078);
    geni(0x2000,0x2500,0x2401); /* S, MODE, OBJECT_LINEAR */
    GLfloat plane[]={0,0,0,.75f};genfv(0x2000,0x2501,plane);enable(0x0c60);
    draw_arrays(GL_TRIANGLES,0,3);pixel(read,0,255,0,255);assert(!error());
    geni(0x2003,0x2500,0x2401);plane[3]=2;genfv(0x2003,0x2501,plane);enable(0x0c63);
    draw_arrays(GL_TRIANGLES,0,3);pixel(read,255,0,0,255);assert(!error());
    disable(0x0c63);
    /* Eye plane is captured using inverse modelview at setter time. */
    const GLfloat translated[]={1,0,0,0,0,1,0,0,0,0,1,0,1,0,0,1};
    const GLfloat identity[]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    matrix_mode(0x1700);load_matrix(translated);
    plane[0]=.5f;plane[3]=.75f;genfv(0x2000,0x2502,plane);
    GLfloat captured[4];getgen(0x2000,0x2502,captured);assert(captured[0]==.5f&&captured[3]==.25f);
    geni(0x2000,0x2500,0x2400);load_matrix(identity);
    draw_arrays(GL_TRIANGLES,0,3);pixel(read,255,0,0,255);assert(!error());
    push_attrib(0x40000); /* TEXTURE_BIT restores modes/planes/enables. */
    geni(0x2000,0x2500,0x2401);plane[0]=0;plane[3]=.75f;genfv(0x2000,0x2501,plane);
    draw_arrays(GL_TRIANGLES,0,3);pixel(read,0,255,0,255);
    pop_attrib();draw_arrays(GL_TRIANGLES,0,3);pixel(read,255,0,0,255);assert(!error());
    geni(0x2003,0x2500,0x2402);assert(error()==GL_INVALID_ENUM); /* Sphere Q is illegal. */
    /* Normal-map generation uses inverse-transpose normals. */
    normal3(1,0,1);geni(0x2000,0x2500,0x8511);
    draw_arrays(GL_TRIANGLES,0,3);pixel(read,0,255,0,255);assert(!error());
    const GLfloat nonuniform[]={2,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};load_matrix(nonuniform);
    draw_arrays(GL_TRIANGLES,0,3);pixel(read,255,0,0,255);assert(!error());load_matrix(identity);
    GLuint (*gen_lists)(GLsizei)=dlsym(lib,"glGenLists");
    void (*new_list)(GLuint,GLenum)=dlsym(lib,"glNewList");
    void (*end_list)(void)=dlsym(lib,"glEndList");
    void (*call_list)(GLuint)=dlsym(lib,"glCallList");assert(gen_lists&&new_list&&end_list&&call_list);
    GLuint texgen_list=gen_lists(1);new_list(texgen_list,0x1300);
    geni(0x2000,0x2500,0x2401);plane[0]=0;plane[3]=.25f;genfv(0x2000,0x2501,plane);end_list();
    draw_arrays(GL_TRIANGLES,0,3);pixel(read,0,255,0,255); /* compile leaves normal-map state alone */
    call_list(texgen_list);draw_arrays(GL_TRIANGLES,0,3);pixel(read,255,0,0,255);assert(!error());
    disable(0x0c60);draw_arrays(GL_TRIANGLES,0,3);pixel(read,255,0,0,255);assert(!error());
    /* Doom 3's normal-map pass combines a 2D bump map with a normalization
       cube and writes DOT3_RGBA into destination alpha. */
    void (*multi_coord)(GLenum,GLfloat,GLfloat,GLfloat,GLfloat)=dlsym(lib,"glMultiTexCoord4f");assert(multi_coord);
    active(GL_TEXTURE0);bind(GL_TEXTURE_2D,textures[0]);enable(GL_TEXTURE_2D);
    const unsigned char encoded_normal[]={128,128,255,64},negative_normal[]={128,128,0,255};
    image(GL_TEXTURE_2D,0,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,encoded_normal);
    env(0x2300,0x2200,0x1e01);
    active(GL_TEXTURE1);client(GL_TEXTURE1);disable_client(0x8078);disable(GL_TEXTURE_2D);
    GLuint cube;gen(1,&cube);bind(GL_TEXTURE_CUBE_MAP,cube);
    param(GL_TEXTURE_CUBE_MAP,GL_TEXTURE_MIN_FILTER,GL_NEAREST);param(GL_TEXTURE_CUBE_MAP,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    const unsigned char cube_normal[]={128,128,255,255};
    for(unsigned face=0;face<6;face++)image(GL_TEXTURE_CUBE_MAP_POSITIVE_X+face,0,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,face?negative_normal:cube_normal);
    enable(GL_TEXTURE_CUBE_MAP);multi_coord(GL_TEXTURE1,1,0,0,1);
    env(0x2300,0x2200,0x8570);env(0x2300,0x8571,0x86af); /* COMBINE, DOT3_RGBA */
    env(0x2300,0x8580,GL_TEXTURE);env(0x2300,0x8581,0x8578);
    env(0x2300,0x8590,GL_SRC_COLOR);env(0x2300,0x8591,GL_SRC_COLOR);
    env(0x2300,0x8573,1);env(0x2300,0x0d1c,1);
    draw_arrays(GL_TRIANGLES,0,3);pixel(read,255,255,255,255);assert(!error());
    multi_coord(GL_TEXTURE1,-1,0,0,1);draw_arrays(GL_TRIANGLES,0,3);pixel(read,0,0,0,0);assert(!error());
    multi_coord(GL_TEXTURE1,1,0,0,1);env(0x2300,0x8571,0x86ae); /* DOT3_RGB leaves alpha combine intact */
    env(0x2300,0x8572,0x2100);env(0x2300,0x8588,GL_TEXTURE);env(0x2300,0x8589,0x8578);
    env(0x2300,0x8598,GL_SRC_ALPHA);env(0x2300,0x8599,GL_SRC_ALPHA);
    draw_arrays(GL_TRIANGLES,0,3);pixel(read,255,255,255,64);assert(!error());
    disable(GL_TEXTURE_CUBE_MAP);enable(GL_TEXTURE_2D);bind(GL_TEXTURE_2D,textures[1]);
    const unsigned char green[]={0,255,0,255};image(GL_TEXTURE_2D,0,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,green);
    env(0x2300,0x2200,0x1e01);draw_arrays(GL_TRIANGLES,0,3);pixel(read,0,255,0,255);assert(!error());
    /* GL_COMBINE + GL_INTERPOLATE with GL_SOURCE2/OPERAND2 + glGetTexEnv* + GL_QUAD_STRIP + indexed GL_QUADS */
    {
        void (*envfv)(GLenum,GLenum,const GLfloat*)=dlsym(lib,"glTexEnvfv");
        void (*get_enviv)(GLenum,GLenum,GLint*)=dlsym(lib,"glGetTexEnviv");
        void (*get_envfv)(GLenum,GLenum,GLfloat*)=dlsym(lib,"glGetTexEnvfv");
        assert(envfv&&get_enviv&&get_envfv);
        active(GL_TEXTURE1);disable(GL_TEXTURE_2D);
        active(GL_TEXTURE0);enable(GL_TEXTURE_2D);bind(GL_TEXTURE_2D,textures[1]);
        client(GL_TEXTURE0);enable_client(0x8078);
        enable_client(0x8076); /* GL_COLOR_ARRAY */
        const unsigned char tex_c[]={200,0,0,255};
        image(GL_TEXTURE_2D,0,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,tex_c);
        const GLfloat env_col[]={0.0f,1.0f,0.0f,0.5f};
        envfv(0x2300,0x2201,env_col); /* GL_TEXTURE_ENV_COLOR */
        env(0x2300,0x2200,0x8570);    /* GL_COMBINE */
        env(0x2300,0x8571,0x8575);    /* GL_COMBINE_RGB = GL_INTERPOLATE */
        env(0x2300,0x8572,0x8575);    /* GL_COMBINE_ALPHA = GL_INTERPOLATE */
        env(0x2300,0x8580,0x1702);    /* GL_SOURCE0_RGB = GL_TEXTURE */
        env(0x2300,0x8581,0x8578);    /* GL_SOURCE1_RGB = GL_PREVIOUS */
        env(0x2300,0x8582,0x8576);    /* GL_SOURCE2_RGB = GL_CONSTANT */
        env(0x2300,0x8588,0x1702);    /* GL_SOURCE0_ALPHA = GL_TEXTURE */
        env(0x2300,0x8589,0x8578);    /* GL_SOURCE1_ALPHA = GL_PREVIOUS */
        env(0x2300,0x858A,0x8576);    /* GL_SOURCE2_ALPHA = GL_CONSTANT */
        env(0x2300,0x8590,0x0300);    /* GL_OPERAND0_RGB = GL_SRC_COLOR */
        env(0x2300,0x8591,0x0300);    /* GL_OPERAND1_RGB = GL_SRC_COLOR */
        env(0x2300,0x8592,0x0302);    /* GL_OPERAND2_RGB = GL_SRC_ALPHA (0.5) */
        env(0x2300,0x8598,0x0302);    /* GL_OPERAND0_ALPHA = GL_SRC_ALPHA */
        env(0x2300,0x8599,0x0302);    /* GL_OPERAND1_ALPHA = GL_SRC_ALPHA */
        env(0x2300,0x859A,0x0302);    /* GL_OPERAND2_ALPHA = GL_SRC_ALPHA (0.5) */
        assert(!error());
        GLint q=0;
        get_enviv(0x2300,0x8582,&q);assert(q==0x8576);
        get_enviv(0x2300,0x8592,&q);assert(q==0x0302);
        get_enviv(0x2300,0x2200,&q);assert(q==0x8570);
        GLfloat qc[4]={0};
        get_envfv(0x2300,0x2201,qc);assert(qc[1]>0.99f&&qc[3]>0.49f&&qc[3]<0.51f);
        assert(!error());
        GLfloat qs_pos[]={9,9, -1,-1, -1,1, 1,-1, 1,1};
        GLfloat qs_uv[10]={0.5f,0.5f, 0.5f,0.5f, 0.5f,0.5f, 0.5f,0.5f, 0.5f,0.5f};
        unsigned char qs_col[]={0,0,0,255, 0,0,200,127, 0,0,200,127, 0,0,200,127, 0,0,200,127};
        vertex(2,GL_FLOAT,0,qs_pos);
        color(4,GL_UNSIGNED_BYTE,0,qs_col);
        client(GL_TEXTURE0);texcoord(2,GL_FLOAT,0,qs_uv);
        /* Arg0=tex(200,0,0,255), Arg1=prev(0,0,200,127), Arg2=0.5 -> (100,0,100,191) */
        GLushort qs_idx[]={1,3,4,2};
        draw(0x0007,4,GL_UNSIGNED_SHORT,qs_idx); /* indexed GL_QUADS with begin=1 */
        pixel(read,100,0,100,191);assert(!error());
        /* Verify GL_QUAD_STRIP via glDrawArrays */
        env(0x2300,0x2200,0x1e01); /* GL_REPLACE */
        draw_arrays(0x0008,1,4); /* GL_QUAD_STRIP */
        pixel(read,200,0,0,255);assert(!error());
        /* Verify GL_BLEND mode roundtrips cleanly via glGetTexEnviv */
        env(0x2300,0x2200,0x0be2); /* GL_BLEND */
        get_enviv(0x2300,0x2200,&q);assert(q==0x0be2);assert(!error());
        /* Verify GL_FLAT GL_QUADS, GL_QUAD_STRIP, and GL_POLYGON run cleanly on fast path */
        void (*shade)(GLenum)=dlsym(lib,"glShadeModel");
        assert(shade);
        env(0x2300,0x2200,0x1e01); /* GL_REPLACE */
        shade(0x1d00); /* GL_FLAT */
        GLfloat flat_quad[]={-1,-1, 1,-1, 1,1, -1,1};
        GLfloat flat_strip[]={-1,-1, -1,1, 1,-1, 1,1};
        vertex(2,GL_FLOAT,0,flat_quad);
        draw_arrays(0x0007,0,4);pixel(read,200,0,0,255);assert(!error());
        draw_arrays(0x0009,0,4);pixel(read,200,0,0,255);assert(!error());
        GLushort flat_idx[]={0,1,2,3};
        draw(0x0007,4,GL_UNSIGNED_SHORT,flat_idx);pixel(read,200,0,0,255);assert(!error());
        draw(0x0009,4,GL_UNSIGNED_SHORT,flat_idx);pixel(read,200,0,0,255);assert(!error());
        vertex(2,GL_FLOAT,0,flat_strip);
        draw_arrays(0x0008,0,4);pixel(read,200,0,0,255);assert(!error());
        draw(0x0008,4,GL_UNSIGNED_SHORT,flat_idx);pixel(read,200,0,0,255);assert(!error());
        shade(0x1d01); /* GL_SMOOTH */
    }
    free(v);
    gd_context_destroy(ctx);
    assert(gd_context_release());
    assert(gd_runtime_shutdown());
    return 0;
}
