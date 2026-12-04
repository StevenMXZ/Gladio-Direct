#include "direct_api.h"

/* Most object classes use native names, but textures are virtualized by the
 * desktop frontend. Debug labels must use the same translation as uploads. */
static bool debug_name(GLenum identifier,GLuint name,GLuint* native) {
    *native=name;
    if(identifier==GL_TEXTURE) {
        GLTexture* texture=GLTexture_get(name);
        if(!name||!texture->id){gd_api_error(GL_INVALID_VALUE);return false;}
        *native=texture->id;
    }
    return true;
}
API(void,glDebugMessageControl,(GLenum source,GLenum type,GLenum severity,GLsizei count,const GLuint* ids,GLboolean enabled)) { if(gd_api_state_change()) glDebugMessageControl(source,type,severity,count,ids,enabled); }
API(void,glDebugMessageInsert,(GLenum source,GLenum type,GLuint id,GLenum severity,GLsizei length,const GLchar* message)) { if(gd_api_state_change()) glDebugMessageInsert(source,type,id,severity,length,message); }
API(void,glDebugMessageCallback,(GLDEBUGPROC callback,const void* user)) { if(gd_api_state_change()) glDebugMessageCallback(callback,user); }
API(void,glPushDebugGroup,(GLenum source,GLuint id,GLsizei length,const GLchar* message)) { if(gd_api_state_change()) glPushDebugGroup(source,id,length,message); }
API(void,glPopDebugGroup,(void)) { if(gd_api_state_change()) glPopDebugGroup(); }
API(void,glObjectLabel,(GLenum identifier,GLuint name,GLsizei length,const GLchar* label)) { if(gd_api_state_change()){GLuint native;if(debug_name(identifier,name,&native))glObjectLabel(identifier,native,length,label);} }
API(void,glGetObjectLabel,(GLenum identifier,GLuint name,GLsizei size,GLsizei* length,GLchar* label)) { if(gd_api_state_change()){GLuint native;if(debug_name(identifier,name,&native))glGetObjectLabel(identifier,native,size,length,label);} }
API(void,glObjectPtrLabel,(const void* pointer,GLsizei length,const GLchar* label)) { if(gd_api_state_change()) glObjectPtrLabel(pointer,length,label); }
API(void,glGetObjectPtrLabel,(const void* pointer,GLsizei size,GLsizei* length,GLchar* label)) { if(gd_api_state_change()) glGetObjectPtrLabel(pointer,size,length,label); }
API(GLuint,glGetDebugMessageLog,(GLuint count,GLsizei size,GLenum* sources,GLenum* types,GLuint* ids,GLenum* severities,GLsizei* lengths,GLchar* messages)) {
    if(!gd_api_state_change())return 0;
    return glGetDebugMessageLog(count,size,sources,types,ids,severities,lengths,messages);
}
/* KHR uses the same ABI; do not request an untranslated desktop driver proc. */
API(void,glDebugMessageControlKHR,(GLenum source,GLenum type,GLenum severity,GLsizei count,const GLuint* ids,GLboolean enabled)) { api_glDebugMessageControl(source,type,severity,count,ids,enabled); }
API(void,glDebugMessageInsertKHR,(GLenum source,GLenum type,GLuint id,GLenum severity,GLsizei length,const GLchar* message)) { api_glDebugMessageInsert(source,type,id,severity,length,message); }
API(void,glDebugMessageCallbackKHR,(GLDEBUGPROC callback,const void* user)) { api_glDebugMessageCallback(callback,user); }
API(void,glPushDebugGroupKHR,(GLenum source,GLuint id,GLsizei length,const GLchar* message)) { api_glPushDebugGroup(source,id,length,message); }
API(void,glPopDebugGroupKHR,(void)) { api_glPopDebugGroup(); }
API(void,glObjectLabelKHR,(GLenum identifier,GLuint name,GLsizei length,const GLchar* label)) { api_glObjectLabel(identifier,name,length,label); }
API(void,glGetObjectLabelKHR,(GLenum identifier,GLuint name,GLsizei size,GLsizei* length,GLchar* label)) { api_glGetObjectLabel(identifier,name,size,length,label); }
API(void,glObjectPtrLabelKHR,(const void* pointer,GLsizei length,const GLchar* label)) { api_glObjectPtrLabel(pointer,length,label); }
API(void,glGetObjectPtrLabelKHR,(const void* pointer,GLsizei size,GLsizei* length,GLchar* label)) { api_glGetObjectPtrLabel(pointer,size,length,label); }
API(GLuint,glGetDebugMessageLogKHR,(GLuint count,GLsizei size,GLenum* sources,GLenum* types,GLuint* ids,GLenum* severities,GLsizei* lengths,GLchar* messages)) {
    return api_glGetDebugMessageLog(count,size,sources,types,ids,severities,lengths,messages);
}
