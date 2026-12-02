#include "direct_api.h"
#include <limits.h>
static bool buffer_target(GLenum target){return indexOfGLTarget(target)<MAX_BUFFER_TARGETS;}
static bool tex_target(GLenum target){return target==GL_TEXTURE_1D||target==GL_TEXTURE_2D||target==GL_TEXTURE_RECTANGLE||target==GL_TEXTURE_3D||target==GL_TEXTURE_CUBE_MAP||target==GL_TEXTURE_2D_ARRAY||target==GL_TEXTURE_1D_ARRAY||(target>=GL_TEXTURE_CUBE_MAP_POSITIVE_X&&target<=GL_TEXTURE_CUBE_MAP_NEGATIVE_Z);}
API(void,glGenBuffers,(GLsizei n,GLuint* ids)){if(gd_api_state_change())glGenBuffers(n,ids);}
API(void,glBindBuffer,(GLenum target,GLuint id)){
    if(!gd_api_state_change())return;if(!buffer_target(target)){gd_api_error(GL_INVALID_ENUM);return;}GLBuffer* existing=SparseArray_get(currentRenderer->clientState.buffers,id);
    if(existing&&existing->deletePending){gd_api_error(GL_INVALID_OPERATION);return;}
    GLBuffer_bind(target,id);gd_collect_shared();
}
API(void,glBufferData,(GLenum target,GLsizeiptr size,const void* data,GLenum usage)){
    if(!gd_api_state_change())return;if(!buffer_target(target)){gd_api_error(GL_INVALID_ENUM);return;}
    GLBuffer* b=GLBuffer_getBound(target);if(!b){gd_api_error(GL_INVALID_OPERATION);return;}
    if(size<0||size>INT_MAX){gd_api_error(GL_INVALID_VALUE);return;}
    glBufferData(target,size,data,usage);b->size=size;
}
API(void,glBufferSubData,(GLenum target,GLintptr offset,GLsizeiptr size,const void* data)){
    if(!gd_api_state_change())return;if(!buffer_target(target)){gd_api_error(GL_INVALID_ENUM);return;}
    GLBuffer* b=GLBuffer_getBound(target);if(!b||offset<0||size<0||offset>b->size||size>b->size-offset){gd_api_error(GL_INVALID_VALUE);return;}
    glBufferSubData(target,offset,size,data);
}
API(void*,glMapBuffer,(GLenum target,GLenum access)){
    if(!gd_api_state_change())return NULL;if(!buffer_target(target)){gd_api_error(GL_INVALID_ENUM);return NULL;}
    GLBuffer* b=GLBuffer_getBound(target);if(!b){gd_api_error(GL_INVALID_OPERATION);return NULL;}
    GLbitfield flags=access==GL_READ_ONLY?GL_MAP_READ_BIT:access==GL_WRITE_ONLY?GL_MAP_WRITE_BIT:access==GL_READ_WRITE?GL_MAP_READ_BIT|GL_MAP_WRITE_BIT:0;
    if(!flags){gd_api_error(GL_INVALID_ENUM);return NULL;}return glMapBufferRange(target,0,b->size,flags);
}
API(void,glGetBufferSubData,(GLenum target,GLintptr offset,GLsizeiptr size,void* data)){
    if(!gd_api_state_change())return;if(!buffer_target(target)){gd_api_error(GL_INVALID_ENUM);return;}
    GLBuffer* b=GLBuffer_getBound(target);if(!b||offset<0||size<0||offset>b->size||size>b->size-offset){gd_api_error(GL_INVALID_VALUE);return;}
    if(!size)return;void* p=glMapBufferRange(target,offset,size,GL_MAP_READ_BIT);if(p){memcpy(data,p,size);glUnmapBuffer(target);}
}
API(void,glDeleteBuffers,(GLsizei n,const GLuint* ids)){
    if(!gd_api_state_change())return;if(n<0){gd_api_error(GL_INVALID_VALUE);return;}
    for(int i=0;i<n;i++)if(ids[i])gd_delete_shared_buffer(ids[i]);
}
API(void,glGenTextures,(GLsizei n,GLuint* ids)){
    if(!gd_api_state_change())return;if(n<0){gd_api_error(GL_INVALID_VALUE);return;}
    for(int i=0;i<n;i++)ids[i]=GLTexture_create();
}
API(void,glBindTexture,(GLenum target,GLuint id)){
    if(!gd_api_state_change())return;if(!tex_target(target)){gd_api_error(GL_INVALID_ENUM);return;}
    if(target>=GL_TEXTURE_CUBE_MAP_POSITIVE_X&&target<=GL_TEXTURE_CUBE_MAP_NEGATIVE_Z){gd_api_error(GL_INVALID_ENUM);return;}
    GLTexture* t=GLTexture_get(id);if(t->id&&t->bound&&t->type!=parseTexTarget(target)){gd_api_error(GL_INVALID_OPERATION);return;}
    GLTexture_bind(target,id);gd_collect_shared();
}
API(void,glDeleteTextures,(GLsizei n,const GLuint* ids)){
    if(!gd_api_state_change())return;if(n<0){gd_api_error(GL_INVALID_VALUE);return;}
    for(int i=0;i<n;i++)if(ids[i])gd_delete_shared_texture(ids[i]);
}
API(GLboolean,glIsTexture,(GLuint id)){
    if(!gd_api_state_change()||!id)return GL_FALSE;GLTexture* t=GLTexture_get(id);return t->id?glIsTexture(t->id):GL_FALSE;
}
API(void,glActiveTexture,(GLenum unit)){
    if(!gd_api_state_change())return;if(unit<GL_TEXTURE0||unit>=GL_TEXTURE0+MAX_TEXTURES){gd_api_error(GL_INVALID_ENUM);return;}GLTexture_setActiveUnit(unit);
}
API(void,glClientActiveTexture,(GLenum unit)){
    if(!gd_api_state_change())return;if(unit<GL_TEXTURE0||unit>=GL_TEXTURE0+MAX_TEXTURES){gd_api_error(GL_INVALID_ENUM);return;}
    currentRenderer->clientState.activeTexCoord=unit-GL_TEXTURE0;
}
API(void,glTexParameterfv,(GLenum target,GLenum pname,const GLfloat* value)){
    if(!gd_api_state_change())return;if(!tex_target(target)){gd_api_error(GL_INVALID_ENUM);return;}GLRenderer_setTexParameter(currentRenderer,target,pname,(GLfloat*)value);
}
API(void,glTexParameterf,(GLenum target,GLenum pname,GLfloat value)){
    if(!gd_api_state_change())return;if(pname==GL_TEXTURE_BORDER_COLOR){gd_api_error(GL_INVALID_ENUM);return;}
    api_glTexParameterfv(target,pname,&value);
}
API(void,glTexParameteri,(GLenum target,GLenum pname,GLint value)){api_glTexParameterf(target,pname,value);}
API(void,glTexParameteriv,(GLenum target,GLenum pname,const GLint* values)){
    GLfloat f[4];int count=pname==GL_TEXTURE_BORDER_COLOR?4:1;for(int i=0;i<count;i++)f[i]=pname==GL_TEXTURE_BORDER_COLOR?(GLfloat)values[i]/INT_MAX:values[i];
    api_glTexParameterfv(target,pname,f);
}
API(void,glGetTexParameteriv,(GLenum target,GLenum pname,GLint* value)){if(gd_api_state_change())glGetTexParameteriv(parseTexTarget(target),pname,value);}
API(void,glGetTexParameterfv,(GLenum target,GLenum pname,GLfloat* value)){if(gd_api_state_change())glGetTexParameterfv(parseTexTarget(target),pname,value);}
static void texture_size(GLenum target,GLint level,GLint format,int w,int h){
    GLTexture* t=GLTexture_getBound(target);if(t&&level==0){t->width=w;t->height=h;t->originFormat=format;if(t->generateMipmap)glGenerateMipmap(parseTexTarget(target));}
}
API(void,glTexImage2D,(GLenum target,GLint level,GLint internal,GLsizei width,GLsizei height,GLint border,GLenum format,GLenum type,const void* pixels)){
    if(!gd_api_state_change())return;if(!tex_target(target)){gd_api_error(GL_INVALID_ENUM);return;}
    if(width<0||height<0||border){gd_api_error(GL_INVALID_VALUE);return;}
    GLint original=internal;void* data=(void*)pixels;GLenum native=parseTexTarget(target);
    /* Preserve the app's pack/unpack state and PBO offset. Native BGRA is used
       when supported; packed legacy formats are normalized by the core. */
    convertTexImageFormat(native,&internal,&format,&type,NULL,0);
    glTexImage2D(native,level,internal,width,height,0,format,type,data);texture_size(target,level,original,width,height);
}
API(void,glTexSubImage2D,(GLenum target,GLint level,GLint x,GLint y,GLsizei w,GLsizei h,GLenum format,GLenum type,const void* data)){
    if(gd_api_state_change())glTexSubImage2D(parseTexTarget(target),level,x,y,w,h,format,type,data);
}
API(void,glTexImage1D,(GLenum target,GLint level,GLint internal,GLsizei width,GLint border,GLenum format,GLenum type,const void* pixels)){
    if(target!=GL_TEXTURE_1D){gd_api_error(GL_INVALID_ENUM);return;}api_glTexImage2D(target,level,internal,width,1,border,format,type,pixels);
}
API(void,glTexSubImage1D,(GLenum target,GLint level,GLint x,GLsizei width,GLenum format,GLenum type,const void* pixels)){
    api_glTexSubImage2D(target,level,x,0,width,1,format,type,pixels);
}
API(void,glTexImage3D,(GLenum target,GLint level,GLint internal,GLsizei w,GLsizei h,GLsizei d,GLint border,GLenum format,GLenum type,const void* pixels)){
    if(!gd_api_state_change())return;GLint original=internal;convertTexImageFormat(parseTexTarget(target),&internal,&format,&type,NULL,0);
    glTexImage3D(parseTexTarget(target),level,internal,w,h,d,border,format,type,pixels);texture_size(target,level,original,w,h);
}
API(void,glTexSubImage3D,(GLenum target,GLint level,GLint x,GLint y,GLint z,GLsizei w,GLsizei h,GLsizei d,GLenum format,GLenum type,const void* pixels)){
    if(gd_api_state_change())glTexSubImage3D(parseTexTarget(target),level,x,y,z,w,h,d,format,type,pixels);
}
static void* decode_blocks(GLenum format,int w,int h,int size,const void* data) {
    if(w<=0||h<=0||w>16384||h>16384||size<getCompressedImageSize(format,w,h,0)){gd_api_error(GL_INVALID_VALUE);return NULL;}
    GLBuffer* pbo=GLBuffer_getBound(GL_PIXEL_UNPACK_BUFFER);void* mapped=NULL;const void* input=data;
    if(pbo){
        if((uintptr_t)data>(uint64_t)pbo->size||(uint64_t)size>(uint64_t)pbo->size-(uintptr_t)data){gd_api_error(GL_INVALID_OPERATION);return NULL;}
        mapped=glMapBufferRange(GL_PIXEL_UNPACK_BUFFER,(GLintptr)data,size,GL_MAP_READ_BIT);input=mapped;
    }
    if(!input)return NULL;
    void* aligned=NULL;
    if((uintptr_t)input%8){aligned=malloc(size);if(!aligned){if(mapped)glUnmapBuffer(GL_PIXEL_UNPACK_BUFFER);return NULL;}memcpy(aligned,input,size);input=aligned;}
    void* rgba=decompressTexImage2D(format,w,h,(void*)input,h>=128?gd_decode_pool():NULL);free(aligned);
    if(mapped)glUnmapBuffer(GL_PIXEL_UNPACK_BUFFER);
    if(rgba)swapPixelsRedBlue(rgba,4,w*h*4);return rgba;
}
static void unpack_dense(GLint saved[5],bool restore){
    const GLenum names[]={GL_UNPACK_ALIGNMENT,GL_UNPACK_ROW_LENGTH,GL_UNPACK_SKIP_PIXELS,GL_UNPACK_SKIP_ROWS,GL_PIXEL_UNPACK_BUFFER_BINDING};
    if(!restore){for(int i=0;i<5;i++)glGetIntegerv(names[i],&saved[i]);glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);
        for(int i=0;i<4;i++)glPixelStorei(names[i],i?0:1);}
    else{for(int i=0;i<4;i++)glPixelStorei(names[i],saved[i]);glBindBuffer(GL_PIXEL_UNPACK_BUFFER,saved[4]);}
}
API(void,glCompressedTexImage2D,(GLenum target,GLint level,GLenum internal,GLsizei w,GLsizei h,GLint border,GLsizei size,const void* data)){
    if(!gd_api_state_change())return;
    if(!isCompressedFormat(internal)){glCompressedTexImage2D(parseTexTarget(target),level,internal,w,h,border,size,data);texture_size(target,level,internal,w,h);return;}
    if(w<=0||h<=0||w>16384||h>16384||border||size<getCompressedImageSize(internal,w,h,0)){gd_api_error(GL_INVALID_VALUE);return;}
    bool has_data=data||GLBuffer_getBound(GL_PIXEL_UNPACK_BUFFER);void* rgba=has_data?decode_blocks(internal,w,h,size,data):NULL;
    if(has_data&&!rgba)return;GLint saved[5];unpack_dense(saved,false);
    glTexImage2D(parseTexTarget(target),level,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,rgba);
    unpack_dense(saved,true);free(rgba);texture_size(target,level,internal,w,h);
}
API(void,glCompressedTexSubImage2D,(GLenum target,GLint level,GLint x,GLint y,GLsizei w,GLsizei h,GLenum format,GLsizei size,const void* data)){
    if(!gd_api_state_change())return;
    if(!isCompressedFormat(format)){glCompressedTexSubImage2D(parseTexTarget(target),level,x,y,w,h,format,size,data);return;}
    if(!w||!h)return;void* rgba=decode_blocks(format,w,h,size,data);if(!rgba)return;
    GLint saved[5];unpack_dense(saved,false);
    glTexSubImage2D(parseTexTarget(target),level,x,y,w,h,GL_RGBA,GL_UNSIGNED_BYTE,rgba);
    unpack_dense(saved,true);free(rgba);
}
API(void,glGenerateMipmap,(GLenum target)){if(gd_api_state_change())glGenerateMipmap(parseTexTarget(target));}
API(void,glGenFramebuffers,(GLsizei n,GLuint* ids)){if(gd_api_state_change())glGenFramebuffers(n,ids);}
API(void,glBindFramebuffer,(GLenum target,GLuint id)){
    if(!gd_api_state_change())return;if(target!=GL_FRAMEBUFFER&&target!=GL_READ_FRAMEBUFFER&&target!=GL_DRAW_FRAMEBUFFER){gd_api_error(GL_INVALID_ENUM);return;}
    GLClientState* s=&currentRenderer->clientState;
    if(target==GL_FRAMEBUFFER||target==GL_DRAW_FRAMEBUFFER){GLuint f=id?id:gd_default_framebuffer(GL_DRAW_FRAMEBUFFER);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,f);s->framebuffer[0]=s->framebuffer[1]=f;}
    if(target==GL_FRAMEBUFFER||target==GL_READ_FRAMEBUFFER){GLuint f=id?id:gd_default_framebuffer(GL_READ_FRAMEBUFFER);glBindFramebuffer(GL_READ_FRAMEBUFFER,f);s->framebuffer[2]=f;}
}
API(void,glDeleteFramebuffers,(GLsizei n,const GLuint* ids)){
    if(!gd_api_state_change())return;if(n<0){gd_api_error(GL_INVALID_VALUE);return;}
    for(int i=0;i<n;i++){if(!ids[i])continue;
        if(currentRenderer->clientState.framebuffer[1]==ids[i])api_glBindFramebuffer(GL_DRAW_FRAMEBUFFER,0);
        if(currentRenderer->clientState.framebuffer[2]==ids[i])api_glBindFramebuffer(GL_READ_FRAMEBUFFER,0);
        glDeleteFramebuffers(1,&ids[i]);}
}
API(void,glFramebufferTexture2D,(GLenum target,GLenum attachment,GLenum textarget,GLuint id,GLint level)){
    if(!gd_api_state_change())return;GLTexture* t=id?GLTexture_get(id):NULL;
    glFramebufferTexture2D(target,attachment,parseTexTarget(textarget),t?t->id:0,level);
}
API(void,glFramebufferTextureLayer,(GLenum target,GLenum attachment,GLuint id,GLint level,GLint layer)){
    if(!gd_api_state_change())return;GLTexture* t=id?GLTexture_get(id):NULL;
    glFramebufferTextureLayer(target,attachment,t?t->id:0,level,layer);
}
API(void,glBindRenderbuffer,(GLenum target,GLuint id)){
    if(!gd_api_state_change())return;currentRenderer->clientState.renderbuffer=id;glBindRenderbuffer(target,id);
}
API(void,glRenderbufferStorage,(GLenum target,GLenum format,GLsizei w,GLsizei h)){
    if(!gd_api_state_change())return;if(format==GL_DEPTH_COMPONENT)format=GL_DEPTH_COMPONENT24;
    glRenderbufferStorage(target,format,w,h);
}
API(void,glDrawBuffer,(GLenum buffer)){
    if(!gd_api_state_change())return;GLuint bound=currentRenderer->clientState.framebuffer[1];
    if(bound==gd_default_framebuffer(GL_DRAW_FRAMEBUFFER)){
        if(buffer==GL_FRONT||buffer==GL_FRONT_LEFT||buffer==GL_BACK||buffer==GL_BACK_LEFT||buffer==GL_FRONT_AND_BACK){currentRenderer->drawFront=buffer==GL_FRONT||buffer==GL_FRONT_LEFT;buffer=bound?GL_COLOR_ATTACHMENT0:GL_BACK;}
    }glDrawBuffers(1,&buffer);
}
API(void,glDrawBuffers,(GLsizei count,const GLenum* buffers)){
    if(!gd_api_state_change())return;if(count==1){api_glDrawBuffer(buffers[0]);return;}glDrawBuffers(count,buffers);
}
API(void,glReadBuffer,(GLenum buffer)){
    if(!gd_api_state_change())return;GLuint bound=currentRenderer->clientState.framebuffer[2];
    if(bound==gd_default_framebuffer(GL_READ_FRAMEBUFFER)&&(buffer==GL_FRONT||buffer==GL_BACK||buffer==GL_FRONT_LEFT||buffer==GL_BACK_LEFT))buffer=bound?GL_COLOR_ATTACHMENT0:GL_BACK;
    glReadBuffer(buffer);
}

API(GLboolean,glIsBuffer,(GLuint id)){
    if(!gd_api_state_change())return 0;GLBuffer* b=SparseArray_get(currentRenderer->clientState.buffers,id);
    return b&&b->deletePending?0:glIsBuffer(id);
}
API(void,glBindBufferBase,(GLenum target,GLuint index,GLuint id)){
    if(!gd_api_state_change())return;if(!buffer_target(target)){gd_api_error(GL_INVALID_ENUM);return;}
    glBindBufferBase(target,index,id);GLBuffer_bind(target,id);
}
API(void,glBindBufferRange,(GLenum target,GLuint index,GLuint id,GLintptr offset,GLsizeiptr size)){
    if(!gd_api_state_change())return;if(!buffer_target(target)){gd_api_error(GL_INVALID_ENUM);return;}
    glBindBufferRange(target,index,id,offset,size);GLBuffer_bind(target,id);
}
