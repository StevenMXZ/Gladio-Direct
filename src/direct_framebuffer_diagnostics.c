#include "direct_api.h"

/* Only inspect failed application status queries, and only with profiling.
 * Metadata queries do not read pixels or wait for GPU completion. */
static GLenum texture_binding(GLenum target) {
    switch(target) {
    case GL_TEXTURE_2D:return GL_TEXTURE_BINDING_2D;
    case GL_TEXTURE_3D:return GL_TEXTURE_BINDING_3D;
    case GL_TEXTURE_CUBE_MAP:return GL_TEXTURE_BINDING_CUBE_MAP;
    case GL_TEXTURE_2D_ARRAY:return GL_TEXTURE_BINDING_2D_ARRAY;
    case GL_TEXTURE_CUBE_MAP_ARRAY:return GL_TEXTURE_BINDING_CUBE_MAP_ARRAY;
    case GL_TEXTURE_2D_MULTISAMPLE:return GL_TEXTURE_BINDING_2D_MULTISAMPLE;
    case GL_TEXTURE_2D_MULTISAMPLE_ARRAY:return GL_TEXTURE_BINDING_2D_MULTISAMPLE_ARRAY;
    default:return GL_NONE;
    }
}
static void describe_attachment(GLenum target,GLenum attachment) {
    GLint kind=GL_NONE,name=0;
    glGetFramebufferAttachmentParameteriv(target,attachment,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE,&kind);
    if(kind==GL_NONE)return;
    glGetFramebufferAttachmentParameteriv(target,attachment,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME,&name);
    if(kind==GL_TEXTURE) {
        GLTexture* image=NULL;
        for(int i=0;i<currentRenderer->clientState.textures->size;i++) {
            GLTexture* item=currentRenderer->clientState.textures->entries[i].value;
            if(item->id==(GLuint)name){image=item;break;}
        }
        GLint level=0,w=0,h=0,format=0,layer=0;
        glGetFramebufferAttachmentParameteriv(target,attachment,GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LEVEL,&level);
        glGetFramebufferAttachmentParameteriv(target,attachment,GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LAYER,&layer);
        if(image) {
            GLenum binding=texture_binding(image->type),query=image->type;
            if(image->type==GL_TEXTURE_CUBE_MAP) {
                GLint face=0;glGetFramebufferAttachmentParameteriv(target,attachment,GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_CUBE_MAP_FACE,&face);
                query=face?face:GL_TEXTURE_CUBE_MAP_POSITIVE_X;
            }
            if(binding) {
                GLint saved=0;glGetIntegerv(binding,&saved);glBindTexture(image->type,name);
                glGetTexLevelParameteriv(query,level,GL_TEXTURE_WIDTH,&w);
                glGetTexLevelParameteriv(query,level,GL_TEXTURE_HEIGHT,&h);
                glGetTexLevelParameteriv(query,level,GL_TEXTURE_INTERNAL_FORMAT,&format);
                glBindTexture(image->type,saved);
            }
        }
        println("GladioFramebufferAttachment attachment=0x%x type=texture native=%u logical=%u target=0x%x level=%d layer=%d width=%d height=%d format=0x%x requested=0x%x",
            attachment,name,image?image->name:0,image?image->type:0,level,layer,w,h,format,image?image->originFormat:0);
    } else if(kind==GL_RENDERBUFFER) {
        GLint saved,w=0,h=0,format=0,samples=0;
        glGetIntegerv(GL_RENDERBUFFER_BINDING,&saved);glBindRenderbuffer(GL_RENDERBUFFER,name);
        glGetRenderbufferParameteriv(GL_RENDERBUFFER,GL_RENDERBUFFER_WIDTH,&w);
        glGetRenderbufferParameteriv(GL_RENDERBUFFER,GL_RENDERBUFFER_HEIGHT,&h);
        glGetRenderbufferParameteriv(GL_RENDERBUFFER,GL_RENDERBUFFER_INTERNAL_FORMAT,&format);
        glGetRenderbufferParameteriv(GL_RENDERBUFFER,GL_RENDERBUFFER_SAMPLES,&samples);
        glBindRenderbuffer(GL_RENDERBUFFER,saved);
        println("GladioFramebufferAttachment attachment=0x%x type=renderbuffer native=%u width=%d height=%d format=0x%x samples=%d",attachment,name,w,h,format,samples);
    }
}
GLenum gd_check_framebuffer_status(GLenum target) {
    GLenum status=glCheckFramebufferStatus(target);
    if(status && status!=GL_FRAMEBUFFER_COMPLETE && currentRenderer->profile.enabled && currentRenderer->incompleteDiagnostics<16) {
        ++currentRenderer->incompleteDiagnostics;
        GLint framebuffer=0,colors=0;
        glGetIntegerv(target==GL_READ_FRAMEBUFFER?GL_READ_FRAMEBUFFER_BINDING:GL_DRAW_FRAMEBUFFER_BINDING,&framebuffer);
        println("GladioFramebufferIncomplete context=%d framebuffer=%u target=0x%x status=0x%x sequence=%u",currentRenderer->contextId,framebuffer,target,status,currentRenderer->incompleteDiagnostics);
        if(framebuffer) {
            glGetIntegerv(GL_MAX_COLOR_ATTACHMENTS,&colors);
            for(GLint i=0;i<MIN(colors,8);i++)describe_attachment(target,GL_COLOR_ATTACHMENT0+i);
            describe_attachment(target,GL_DEPTH_ATTACHMENT);describe_attachment(target,GL_STENCIL_ATTACHMENT);
        }
    }
    return status;
}
