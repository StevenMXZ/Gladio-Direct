#include "compressed_texture.h"
#include "direct_api.h"
#ifndef GL_QUERY_RESULT_NO_WAIT
#define GL_QUERY_RESULT_NO_WAIT 0x9194
#endif
#ifndef GL_VERTEX_ATTRIB_ARRAY_LONG
#define GL_VERTEX_ATTRIB_ARRAY_LONG 0x874e
#endif
/* Named operations use the ordinary frontends and restore both driver and CPU
 * bindings. They must not expose internal EGL/AHB default framebuffer names. */
extern void
front_glBindRenderbuffer(GLenum target,
                         GLuint renderbuffer) __asm__("glBindRenderbuffer");
extern void front_glBufferData(GLenum target, GLsizeiptr size, const void *data,
                               GLenum usage) __asm__("glBufferData");
extern void front_glBufferStorage(GLenum target, GLsizeiptr size,
                                  const void *data,
                                  GLbitfield flags) __asm__("glBufferStorage");
extern void front_glBufferSubData(GLenum target, GLintptr offset,
                                  GLsizeiptr size,
                                  const void *data) __asm__("glBufferSubData");
extern void front_glClearBufferfi(GLenum buffer, GLint drawbuffer,
                                  GLfloat depth,
                                  GLint stencil) __asm__("glClearBufferfi");
extern void
front_glClearBufferfv(GLenum buffer, GLint drawbuffer,
                      const GLfloat *value) __asm__("glClearBufferfv");
extern void
front_glClearBufferiv(GLenum buffer, GLint drawbuffer,
                      const GLint *value) __asm__("glClearBufferiv");
extern void
front_glClearBufferuiv(GLenum buffer, GLint drawbuffer,
                       const GLuint *value) __asm__("glClearBufferuiv");
extern void
front_glCopyBufferSubData(GLenum readTarget, GLenum writeTarget,
                          GLintptr readOffset, GLintptr writeOffset,
                          GLsizeiptr size) __asm__("glCopyBufferSubData");
extern void front_glDrawBuffer(GLenum buf) __asm__("glDrawBuffer");
extern void front_glDrawBuffers(GLsizei n,
                                const GLenum *bufs) __asm__("glDrawBuffers");
extern void front_glFlushMappedBufferRange(
    GLenum target, GLintptr offset,
    GLsizeiptr length) __asm__("glFlushMappedBufferRange");
extern void front_glFramebufferRenderbuffer(
    GLenum target, GLenum attachment, GLenum renderbuffertarget,
    GLuint renderbuffer) __asm__("glFramebufferRenderbuffer");
extern void
front_glFramebufferTexture(GLenum target, GLenum attachment, GLuint texture,
                           GLint level) __asm__("glFramebufferTexture");
extern void front_glFramebufferTextureLayer(
    GLenum target, GLenum attachment, GLuint texture, GLint level,
    GLint layer) __asm__("glFramebufferTextureLayer");
extern void front_glGetBufferParameteri64v(
    GLenum target, GLenum pname,
    GLint64 *params) __asm__("glGetBufferParameteri64v");
extern void
front_glGetBufferParameteriv(GLenum target, GLenum pname,
                             GLint *params) __asm__("glGetBufferParameteriv");
extern void
front_glGetBufferPointerv(GLenum target, GLenum pname,
                          void **params) __asm__("glGetBufferPointerv");
extern void front_glGetBufferSubData(GLenum target, GLintptr offset,
                                     GLsizeiptr size,
                                     void *data) __asm__("glGetBufferSubData");
extern void front_glGetFramebufferAttachmentParameteriv(
    GLenum target, GLenum attachment, GLenum pname,
    GLint *params) __asm__("glGetFramebufferAttachmentParameteriv");
extern void front_glGetRenderbufferParameteriv(
    GLenum target, GLenum pname,
    GLint *params) __asm__("glGetRenderbufferParameteriv");
extern void *front_glMapBuffer(GLenum target,
                               GLenum access) __asm__("glMapBuffer");
extern void *
front_glMapBufferRange(GLenum target, GLintptr offset, GLsizeiptr length,
                       GLbitfield access) __asm__("glMapBufferRange");
extern void front_glReadBuffer(GLenum src) __asm__("glReadBuffer");
extern void
front_glRenderbufferStorage(GLenum target, GLenum internalformat, GLsizei width,
                            GLsizei height) __asm__("glRenderbufferStorage");
extern void front_glRenderbufferStorageMultisample(
    GLenum target, GLsizei samples, GLenum internalformat, GLsizei width,
    GLsizei height) __asm__("glRenderbufferStorageMultisample");
extern GLboolean front_glUnmapBuffer(GLenum target) __asm__("glUnmapBuffer");

extern void
front_glBindFramebuffer(GLenum target,
                        GLuint framebuffer) __asm__("glBindFramebuffer");

/* Named operations temporarily select native objects but restore logical
 * bindings immediately. Keep the scratch bindings across adjacent named calls;
 * every ordinary API boundary materializes the logical bindings before use. */
void gd_dsa_materialize(unsigned keep) {
  GLRenderer* r=currentRenderer;
  if(!r)return;
  unsigned dirty=r->dsaPending & ~keep;
  if(!dirty)return;
  if(r->profile.enabled)r->profile.dsaRestores+=__builtin_popcount(dirty);
  r->dsaPending &= ~dirty;
  if(dirty & GD_DSA_BUFFER){
    glBindBuffer(GL_COPY_WRITE_BUFFER,r->dsaBufferRestoreNative);
  }
  bool draw=false;
  if((dirty & (GD_DSA_READ|GD_DSA_DRAW))==(GD_DSA_READ|GD_DSA_DRAW) &&
      r->clientState.framebuffer[1]==r->clientState.framebuffer[2]){
    glBindFramebuffer(GL_FRAMEBUFFER,r->clientState.framebuffer[1]);draw=true;
    if(r->profile.enabled)r->profile.dsaRestores--;
  }else{
    if(dirty & GD_DSA_READ)glBindFramebuffer(GL_READ_FRAMEBUFFER,r->clientState.framebuffer[2]);
    if(dirty & GD_DSA_DRAW){glBindFramebuffer(GL_DRAW_FRAMEBUFFER,r->clientState.framebuffer[1]);draw=true;}
  }
  for(unsigned i=0;i<MAX_TEXTURE_TARGETS;i++)if(dirty & (GD_DSA_TEXTURE<<i)){
    GLenum target=r->dsaTextureTarget[i];
    GLTexture* t=GLTexture_getBound(target);
    glBindTexture(target,t?t->id:0);
  }
  if(draw)gd_context_update_clip();
}
int gd_dsa_enter(unsigned keep){
  if(!currentRenderer)return 0;
  gd_dsa_materialize(keep);
  currentRenderer->dsaDepth++;
  if(gd_api_state_change())return 1;
  currentRenderer->dsaDepth--;return 0;
}
void gd_dsa_leave(unsigned dirty){
  if(dirty && currentRenderer->profile.enabled)currentRenderer->profile.dsaOps++;
  currentRenderer->dsaPending |= dirty;
  currentRenderer->dsaDepth--;
}
static bool dsa_buffer_begin(GLuint buffer, GLuint *saved) {
  if (!gd_dsa_enter(GD_DSA_BUFFER))
    return false;
  if (!glIsBuffer(buffer)) {
    gd_dsa_leave(0);
    gd_api_error(GL_INVALID_OPERATION);
    return false;
  }
  /* COPY_WRITE is context state, not VAO state. Capture the actual binding
     at the first entry, then retain it across the named sequence. */
  if(currentRenderer->dsaPending & GD_DSA_BUFFER)*saved=currentRenderer->dsaBufferRestoreNative;
  else {GLint native=0;glGetIntegerv(GL_COPY_WRITE_BUFFER_BINDING,&native);*saved=(GLuint)native;}
  GLX_CONTEXT_LOCK();
  GLBuffer* named=SparseArray_get(currentRenderer->clientState.buffers,buffer);
  bool cached=(currentRenderer->dsaPending & GD_DSA_BUFFER) && named &&
      currentRenderer->dsaBufferNative==buffer && currentRenderer->dsaBufferGeneration==named->generation;
  if(cached && currentRenderer->profile.enabled)currentRenderer->profile.dsaReused++;
  if(cached)currentRenderer->clientState.vao->buffer[indexOfGLTarget(GL_COPY_WRITE_BUFFER)]=named;
  GLX_CONTEXT_UNLOCK();
  if(!cached)GLBuffer_bind(GL_COPY_WRITE_BUFFER, buffer);
  named=GLBuffer_getBound(GL_COPY_WRITE_BUFFER);
  currentRenderer->dsaBufferNative=buffer;
  currentRenderer->dsaBufferGeneration=named?named->generation:0;
  return true;
}
static void dsa_buffer_end(GLuint saved) {
  currentRenderer->dsaBufferRestoreNative=saved;
  GLX_CONTEXT_LOCK();
  currentRenderer->clientState.vao->buffer[indexOfGLTarget(GL_COPY_WRITE_BUFFER)]=
      saved?SparseArray_get(currentRenderer->clientState.buffers,saved):NULL;
  GLX_CONTEXT_UNLOCK();
  gd_dsa_leave(GD_DSA_BUFFER);
}
extern void front_glGetIntegerv(GLenum, GLint *) __asm__("glGetIntegerv");
typedef struct {
  GLuint binding[3];
  unsigned dirty;
} DSAFramebuffer;
static bool dsa_framebuffer_begin(GLuint framebuffer, GLenum target,
                                  bool allowDefault, DSAFramebuffer *saved) {
  unsigned keep=target==GL_READ_FRAMEBUFFER?GD_DSA_READ:target==GL_DRAW_FRAMEBUFFER?GD_DSA_DRAW:GD_DSA_READ|GD_DSA_DRAW;
  if (!gd_dsa_enter(keep))
    return false;
  if ((!framebuffer && !allowDefault) ||
      (framebuffer && !glIsFramebuffer(framebuffer))) {
    gd_dsa_leave(0);
    gd_api_error(GL_INVALID_OPERATION);
    return false;
  }
  saved->dirty=keep;
  memcpy(saved->binding, currentRenderer->clientState.framebuffer,
         sizeof(saved->binding));
  GLuint read=framebuffer?framebuffer:gd_default_framebuffer(GL_READ_FRAMEBUFFER);
  GLuint draw=framebuffer?framebuffer:gd_default_framebuffer(GL_DRAW_FRAMEBUFFER);
  bool cached=(currentRenderer->dsaPending & keep)==keep &&
    (!(keep & GD_DSA_READ) || currentRenderer->dsaFramebufferNative[0]==read) &&
    (!(keep & GD_DSA_DRAW) || currentRenderer->dsaFramebufferNative[1]==draw);
  if(cached){
    if(currentRenderer->profile.enabled)currentRenderer->profile.dsaReused++;
    if(keep & GD_DSA_READ)currentRenderer->clientState.framebuffer[2]=read;
    if(keep & GD_DSA_DRAW)currentRenderer->clientState.framebuffer[0]=currentRenderer->clientState.framebuffer[1]=draw;
  }else front_glBindFramebuffer(target, framebuffer);
  if(keep & GD_DSA_READ)currentRenderer->dsaFramebufferNative[0]=read;
  if(keep & GD_DSA_DRAW)currentRenderer->dsaFramebufferNative[1]=draw;
  return true;
}
static void dsa_framebuffer_end(const DSAFramebuffer *saved) {
  memcpy(currentRenderer->clientState.framebuffer, saved->binding,
         sizeof(saved->binding));
  gd_dsa_leave(saved->dirty);
}
API(void, glNamedBufferData,
    (GLuint buffer, GLsizeiptr size, const void *data, GLenum usage)) {
  GLuint saved;
  if (!dsa_buffer_begin(buffer, &saved))
    return;
  front_glBufferData(GL_COPY_WRITE_BUFFER, size, data, usage);
  dsa_buffer_end(saved);
}

API(void, glNamedBufferStorage,
    (GLuint buffer, GLsizeiptr size, const void *data, GLbitfield flags)) {
  GLuint saved;
  if (!dsa_buffer_begin(buffer, &saved))
    return;
  front_glBufferStorage(GL_COPY_WRITE_BUFFER, size, data, flags);
  dsa_buffer_end(saved);
}

API(void, glNamedBufferSubData,
    (GLuint buffer, GLintptr offset, GLsizeiptr size, const void *data)) {
  GLuint saved;
  if (!dsa_buffer_begin(buffer, &saved))
    return;
  front_glBufferSubData(GL_COPY_WRITE_BUFFER, offset, size, data);
  dsa_buffer_end(saved);
}

API(void, glGetNamedBufferSubData,
    (GLuint buffer, GLintptr offset, GLsizeiptr size, void *data)) {
  GLuint saved;
  if (!dsa_buffer_begin(buffer, &saved))
    return;
  front_glGetBufferSubData(GL_COPY_WRITE_BUFFER, offset, size, data);
  dsa_buffer_end(saved);
}

API(void, glGetNamedBufferParameteriv,
    (GLuint buffer, GLenum pname, GLint *params)) {
  GLuint saved;
  if (!dsa_buffer_begin(buffer, &saved))
    return;
  front_glGetBufferParameteriv(GL_COPY_WRITE_BUFFER, pname, params);
  dsa_buffer_end(saved);
}

API(void, glGetNamedBufferParameteri64v,
    (GLuint buffer, GLenum pname, GLint64 *params)) {
  GLuint saved;
  if (!dsa_buffer_begin(buffer, &saved))
    return;
  front_glGetBufferParameteri64v(GL_COPY_WRITE_BUFFER, pname, params);
  dsa_buffer_end(saved);
}

API(void, glGetNamedBufferPointerv,
    (GLuint buffer, GLenum pname, void **params)) {
  GLuint saved;
  if (!dsa_buffer_begin(buffer, &saved))
    return;
  front_glGetBufferPointerv(GL_COPY_WRITE_BUFFER, pname, params);
  dsa_buffer_end(saved);
}

API(void, glFlushMappedNamedBufferRange,
    (GLuint buffer, GLintptr offset, GLsizeiptr length)) {
  GLuint saved;
  if (!dsa_buffer_begin(buffer, &saved))
    return;
  front_glFlushMappedBufferRange(GL_COPY_WRITE_BUFFER, offset, length);
  dsa_buffer_end(saved);
}

API(void *, glMapNamedBuffer, (GLuint buffer, GLenum access)) {
  GLuint saved;
  if (!dsa_buffer_begin(buffer, &saved))
    return NULL;
  void *result = front_glMapBuffer(GL_COPY_WRITE_BUFFER, access);
  dsa_buffer_end(saved);
  return result;
}

API(void *, glMapNamedBufferRange,
    (GLuint buffer, GLintptr offset, GLsizeiptr length, GLbitfield access)) {
  GLuint saved;
  if (!dsa_buffer_begin(buffer, &saved))
    return NULL;
  void *result =
      front_glMapBufferRange(GL_COPY_WRITE_BUFFER, offset, length, access);
  dsa_buffer_end(saved);
  return result;
}

API(GLboolean, glUnmapNamedBuffer, (GLuint buffer)) {
  GLuint saved;
  if (!dsa_buffer_begin(buffer, &saved))
    return GL_FALSE;
  GLboolean result = front_glUnmapBuffer(GL_COPY_WRITE_BUFFER);
  dsa_buffer_end(saved);
  return result;
}

API(void, glCreateBuffers, (GLsizei n, GLuint *buffers)) {
  if (!gd_api_state_change())
    return;
  if (n < 0) {
    gd_api_error(GL_INVALID_VALUE);
    return;
  }
  GLint actual=0;glGetIntegerv(GL_COPY_WRITE_BUFFER_BINDING,&actual);
  GLuint saved=(GLuint)actual;
  glGenBuffers(n, buffers);
  for (GLsizei i = 0; i < n; i++)
    GLBuffer_bind(GL_COPY_WRITE_BUFFER, buffers[i]);
  GLBuffer_bind(GL_COPY_WRITE_BUFFER, saved);
}

API(void, glCopyNamedBufferSubData,
    (GLuint readBuffer, GLuint writeBuffer, GLintptr readOffset,
     GLintptr writeOffset, GLsizeiptr size)) {
  if (!gd_api_state_change())
    return;
  if (!glIsBuffer(readBuffer) || !glIsBuffer(writeBuffer)) {
    gd_api_error(GL_INVALID_OPERATION);
    return;
  }
  GLint actualRead=0,actualWrite=0;
  glGetIntegerv(GL_COPY_READ_BUFFER_BINDING,&actualRead);
  glGetIntegerv(GL_COPY_WRITE_BUFFER_BINDING,&actualWrite);
  GLuint savedRead=(GLuint)actualRead,savedWrite=(GLuint)actualWrite;
  GLBuffer_bind(GL_COPY_READ_BUFFER, readBuffer);
  GLBuffer_bind(GL_COPY_WRITE_BUFFER, writeBuffer);
  front_glCopyBufferSubData(GL_COPY_READ_BUFFER, GL_COPY_WRITE_BUFFER,
                            readOffset, writeOffset, size);
  GLBuffer_bind(GL_COPY_READ_BUFFER, savedRead);
  GLBuffer_bind(GL_COPY_WRITE_BUFFER, savedWrite);
}

API(void, glNamedFramebufferTexture,
    (GLuint framebuffer, GLenum attachment, GLuint texture, GLint level)) {
  DSAFramebuffer saved;
  if (!dsa_framebuffer_begin(framebuffer, GL_DRAW_FRAMEBUFFER, false, &saved))
    return;
  if (texture) {
    GLTexture *image = GLTexture_get(texture);
    if (!image->id || !image->bound) {
      gd_api_error(GL_INVALID_VALUE);
      dsa_framebuffer_end(&saved);
      return;
    }
  }
  front_glFramebufferTexture(GL_DRAW_FRAMEBUFFER, attachment, texture, level);
  dsa_framebuffer_end(&saved);
}

API(void, glNamedFramebufferTextureLayer,
    (GLuint framebuffer, GLenum attachment, GLuint texture, GLint level,
     GLint layer)) {
  DSAFramebuffer saved;
  if (!dsa_framebuffer_begin(framebuffer, GL_DRAW_FRAMEBUFFER, false, &saved))
    return;
  if (texture) {
    GLTexture *image = GLTexture_get(texture);
    if (!image->id || !image->bound) {
      gd_api_error(GL_INVALID_VALUE);
      dsa_framebuffer_end(&saved);
      return;
    }
  }
  front_glFramebufferTextureLayer(GL_DRAW_FRAMEBUFFER, attachment, texture,
                                  level, layer);
  dsa_framebuffer_end(&saved);
}

API(void, glNamedFramebufferRenderbuffer,
    (GLuint framebuffer, GLenum attachment, GLenum renderbuffertarget,
     GLuint renderbuffer)) {
  DSAFramebuffer saved;
  if (!dsa_framebuffer_begin(framebuffer, GL_DRAW_FRAMEBUFFER, false, &saved))
    return;
  front_glFramebufferRenderbuffer(GL_DRAW_FRAMEBUFFER, attachment,
                                  renderbuffertarget, renderbuffer);
  dsa_framebuffer_end(&saved);
}

API(void, glNamedFramebufferParameteri,
    (GLuint framebuffer, GLenum pname, GLint param)) {
  DSAFramebuffer saved;
  if (!dsa_framebuffer_begin(framebuffer, GL_DRAW_FRAMEBUFFER, false, &saved))
    return;
  gd_invalidate_resolve_metadata();
  glFramebufferParameteri(GL_DRAW_FRAMEBUFFER, pname, param);
  dsa_framebuffer_end(&saved);
}

API(void, glGetNamedFramebufferParameteriv,
    (GLuint framebuffer, GLenum pname, GLint *param)) {
  DSAFramebuffer saved;
  if (!dsa_framebuffer_begin(framebuffer, GL_DRAW_FRAMEBUFFER, true, &saved))
    return;
  if (!framebuffer && (pname == GL_DOUBLEBUFFER || pname == GL_STEREO ||
                       pname == GL_SAMPLE_BUFFERS || pname == GL_SAMPLES)) {
    front_glGetIntegerv(pname, param);
  } else
    glGetFramebufferParameteriv(GL_DRAW_FRAMEBUFFER, pname, param);
  dsa_framebuffer_end(&saved);
}

API(void, glGetNamedFramebufferAttachmentParameteriv,
    (GLuint framebuffer, GLenum attachment, GLenum pname, GLint *params)) {
  DSAFramebuffer saved;
  if (!dsa_framebuffer_begin(framebuffer, GL_DRAW_FRAMEBUFFER, true, &saved))
    return;
  front_glGetFramebufferAttachmentParameteriv(GL_DRAW_FRAMEBUFFER, attachment,
                                              pname, params);
  dsa_framebuffer_end(&saved);
}

API(void, glNamedFramebufferDrawBuffers,
    (GLuint framebuffer, GLsizei n, const GLenum *bufs)) {
  DSAFramebuffer saved;
  if (!dsa_framebuffer_begin(framebuffer, GL_DRAW_FRAMEBUFFER, true, &saved))
    return;
  front_glDrawBuffers(n, bufs);
  dsa_framebuffer_end(&saved);
}

API(void, glNamedFramebufferDrawBuffer, (GLuint framebuffer, GLenum buf)) {
  DSAFramebuffer saved;
  if (!dsa_framebuffer_begin(framebuffer, GL_DRAW_FRAMEBUFFER, true, &saved))
    return;
  front_glDrawBuffer(buf);
  dsa_framebuffer_end(&saved);
}

API(void, glNamedFramebufferReadBuffer, (GLuint framebuffer, GLenum src)) {
  DSAFramebuffer saved;
  if (!dsa_framebuffer_begin(framebuffer, GL_READ_FRAMEBUFFER, true, &saved))
    return;
  front_glReadBuffer(src);
  dsa_framebuffer_end(&saved);
}

API(void, glInvalidateNamedFramebufferData,
    (GLuint framebuffer, GLsizei numAttachments, const GLenum *attachments)) {
  DSAFramebuffer saved;
  if (!dsa_framebuffer_begin(framebuffer, GL_DRAW_FRAMEBUFFER, true, &saved))
    return;
  glInvalidateFramebuffer(GL_DRAW_FRAMEBUFFER, numAttachments, attachments);
  dsa_framebuffer_end(&saved);
}

API(void, glInvalidateNamedFramebufferSubData,
    (GLuint framebuffer, GLsizei numAttachments, const GLenum *attachments,
     GLint x, GLint y, GLsizei width, GLsizei height)) {
  DSAFramebuffer saved;
  if (!dsa_framebuffer_begin(framebuffer, GL_DRAW_FRAMEBUFFER, true, &saved))
    return;
  glInvalidateSubFramebuffer(GL_DRAW_FRAMEBUFFER, numAttachments, attachments,
                             x, y, width, height);
  dsa_framebuffer_end(&saved);
}

API(void, glClearNamedFramebufferfv,
    (GLuint framebuffer, GLenum buffer, GLint drawbuffer,
     const GLfloat *value)) {
  DSAFramebuffer saved;
  if (!dsa_framebuffer_begin(framebuffer, GL_DRAW_FRAMEBUFFER, true, &saved))
    return;
  front_glClearBufferfv(buffer, drawbuffer, value);
  dsa_framebuffer_end(&saved);
}

API(void, glClearNamedFramebufferiv,
    (GLuint framebuffer, GLenum buffer, GLint drawbuffer, const GLint *value)) {
  DSAFramebuffer saved;
  if (!dsa_framebuffer_begin(framebuffer, GL_DRAW_FRAMEBUFFER, true, &saved))
    return;
  front_glClearBufferiv(buffer, drawbuffer, value);
  dsa_framebuffer_end(&saved);
}

API(void, glClearNamedFramebufferuiv,
    (GLuint framebuffer, GLenum buffer, GLint drawbuffer,
     const GLuint *value)) {
  DSAFramebuffer saved;
  if (!dsa_framebuffer_begin(framebuffer, GL_DRAW_FRAMEBUFFER, true, &saved))
    return;
  front_glClearBufferuiv(buffer, drawbuffer, value);
  dsa_framebuffer_end(&saved);
}

API(void, glClearNamedFramebufferfi,
    (GLuint framebuffer, GLenum buffer, GLint drawbuffer, GLfloat depth,
     GLint stencil)) {
  DSAFramebuffer saved;
  if (!dsa_framebuffer_begin(framebuffer, GL_DRAW_FRAMEBUFFER, true, &saved))
    return;
  front_glClearBufferfi(buffer, drawbuffer, depth, stencil);
  dsa_framebuffer_end(&saved);
}

API(GLenum, glCheckNamedFramebufferStatus,
    (GLuint framebuffer, GLenum target)) {
  DSAFramebuffer saved;
  if (!dsa_framebuffer_begin(framebuffer,
                             target == GL_READ_FRAMEBUFFER
                                 ? GL_READ_FRAMEBUFFER
                                 : GL_DRAW_FRAMEBUFFER,
                             true, &saved))
    return 0;
  if (target != GL_FRAMEBUFFER && target != GL_READ_FRAMEBUFFER &&
      target != GL_DRAW_FRAMEBUFFER) {
    gd_api_error(GL_INVALID_ENUM);
    dsa_framebuffer_end(&saved);
    return 0;
  }
  GLenum result = gd_check_framebuffer_status(target);
  dsa_framebuffer_end(&saved);
  return result;
}

API(void, glCreateFramebuffers, (GLsizei n, GLuint *framebuffers)) {
  if (!gd_api_state_change())
    return;
  if (n < 0) {
    gd_api_error(GL_INVALID_VALUE);
    return;
  }
  GLint saved;
  glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &saved);
  glGenFramebuffers(n, framebuffers);
  for (GLsizei i = 0; i < n; i++)
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, framebuffers[i]);
  glBindFramebuffer(GL_DRAW_FRAMEBUFFER, saved);
}

API(void, glNamedRenderbufferStorage,
    (GLuint renderbuffer, GLenum internalformat, GLsizei width,
     GLsizei height)) {
  if (!gd_api_state_change())
    return;
  if (!glIsRenderbuffer(renderbuffer)) {
    gd_api_error(GL_INVALID_OPERATION);
    return;
  }
  GLuint saved = currentRenderer->clientState.renderbuffer;
  front_glBindRenderbuffer(GL_RENDERBUFFER, renderbuffer);
  front_glRenderbufferStorage(GL_RENDERBUFFER, internalformat, width, height);
  front_glBindRenderbuffer(GL_RENDERBUFFER, saved);
}

API(void, glNamedRenderbufferStorageMultisample,
    (GLuint renderbuffer, GLsizei samples, GLenum internalformat, GLsizei width,
     GLsizei height)) {
  if (!gd_api_state_change())
    return;
  if (!glIsRenderbuffer(renderbuffer)) {
    gd_api_error(GL_INVALID_OPERATION);
    return;
  }
  GLuint saved = currentRenderer->clientState.renderbuffer;
  front_glBindRenderbuffer(GL_RENDERBUFFER, renderbuffer);
  front_glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples,
                                         internalformat, width, height);
  front_glBindRenderbuffer(GL_RENDERBUFFER, saved);
}

API(void, glGetNamedRenderbufferParameteriv,
    (GLuint renderbuffer, GLenum pname, GLint *params)) {
  if (!gd_api_state_change())
    return;
  if (!glIsRenderbuffer(renderbuffer)) {
    gd_api_error(GL_INVALID_OPERATION);
    return;
  }
  GLuint saved = currentRenderer->clientState.renderbuffer;
  front_glBindRenderbuffer(GL_RENDERBUFFER, renderbuffer);
  front_glGetRenderbufferParameteriv(GL_RENDERBUFFER, pname, params);
  front_glBindRenderbuffer(GL_RENDERBUFFER, saved);
}

API(void, glCreateRenderbuffers, (GLsizei n, GLuint *renderbuffers)) {
  if (!gd_api_state_change())
    return;
  if (n < 0) {
    gd_api_error(GL_INVALID_VALUE);
    return;
  }
  GLint saved;
  glGetIntegerv(GL_RENDERBUFFER_BINDING, &saved);
  glGenRenderbuffers(n, renderbuffers);
  for (GLsizei i = 0; i < n; i++)
    glBindRenderbuffer(GL_RENDERBUFFER, renderbuffers[i]);
  glBindRenderbuffer(GL_RENDERBUFFER, saved);
}

/* The GLES VAO used for a draw is reconstructed from this desktop shadow. */
static GLVertexArrayObject *dsa_vao(GLuint name) {
  if (!gd_api_state_change())
    return NULL;
  GLVertexArrayObject *vao =
      name ? SparseArray_get(&currentRenderer->clientState.vertexArrays, name)
           : (currentRenderer->apiProfile != 1
                  ? &currentRenderer->clientState.defaultVAO
                  : NULL);
  if (!vao)
    gd_api_error(GL_INVALID_OPERATION);
  return vao;
}
API(void, glCreateVertexArrays, (GLsizei n, GLuint *arrays)) {
  if (!gd_api_state_change())
    return;
  if (n < 0) {
    gd_api_error(GL_INVALID_VALUE);
    return;
  }
  GLint saved;
  glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &saved);
  glGenVertexArrays(n, arrays);
  GLClientState *state = &currentRenderer->clientState;
  GLVertexArrayObject *old = state->vao;
  for (GLsizei i = 0; i < n; i++) {
    glBindVertexArray(arrays[i]);
    GLVertexArrayObject_setBound(state, arrays[i]);
    GLVertexArrayObject *vao = state->vao;
    for (unsigned k = 0; k < MAX_GENERIC_VERTEX_ATTRIBS; k++) {
      vao->bindings[k].stride = 16;
      GLVertexAttrib *a = &vao->attribs[GENERIC_VERTEX_ARRAY_INDEX + k];
      a->size = 4;
      a->type = GL_FLOAT;
      a->bindingIndex = k;
      a->separateBinding = true;
    }
  }
  state->vao = old;
  glBindVertexArray(saved);
}
API(void, glEnableVertexArrayAttrib, (GLuint vaobj, GLuint index)) {
  GLVertexArrayObject *vao = dsa_vao(vaobj);
  if (!vao)
    return;
  if (index >= MAX_GENERIC_VERTEX_ATTRIBS) {
    gd_api_error(GL_INVALID_VALUE);
    return;
  }
  vao->attribs[GENERIC_VERTEX_ARRAY_INDEX + index].state =
      VERTEX_ATTRIB_ENABLED;
}
API(void, glDisableVertexArrayAttrib, (GLuint vaobj, GLuint index)) {
  GLVertexArrayObject *vao = dsa_vao(vaobj);
  if (!vao)
    return;
  if (index >= MAX_GENERIC_VERTEX_ATTRIBS) {
    gd_api_error(GL_INVALID_VALUE);
    return;
  }
  vao->attribs[GENERIC_VERTEX_ARRAY_INDEX + index].state = 0;
}
API(void, glVertexArrayVertexBuffer,
    (GLuint vaobj, GLuint bindingindex, GLuint buffer, GLintptr offset,
     GLsizei stride)) {
  GLVertexArrayObject *vao = dsa_vao(vaobj);
  if (!vao)
    return;
  if (bindingindex >= MAX_GENERIC_VERTEX_ATTRIBS || offset < 0 || stride < 0 ||
      stride > 2048) {
    gd_api_error(GL_INVALID_VALUE);
    return;
  }
  if (buffer && !glIsBuffer(buffer)) {
    gd_api_error(GL_INVALID_OPERATION);
    return;
  }
  GDVertexBinding *b = &vao->bindings[bindingindex];
  b->buffer = buffer;
  b->offset = offset;
  b->stride = stride;
  gd_vertex_refresh_binding(vao, bindingindex);
}
API(void, glVertexArrayVertexBuffers,
    (GLuint vaobj, GLuint first, GLsizei count, const GLuint *buffers,
     const GLintptr *offsets, const GLsizei *strides)) {
  GLVertexArrayObject *vao = dsa_vao(vaobj);
  if (!vao)
    return;
  if (count < 0 || first > MAX_GENERIC_VERTEX_ATTRIBS ||
      (GLuint)count > MAX_GENERIC_VERTEX_ATTRIBS - first) {
    gd_api_error(GL_INVALID_OPERATION);
    return;
  }
  for (GLsizei i = 0; i < count; i++) {
    unsigned k = first + i;
    if (!buffers) {
      vao->bindings[k].buffer = 0;
      vao->bindings[k].offset = 0;
      vao->bindings[k].stride = 16;
      gd_vertex_refresh_binding(vao, k);
    } else
      api_glVertexArrayVertexBuffer(vaobj, k, buffers[i], offsets[i],
                                    strides[i]);
  }
}
API(void, glVertexArrayAttribBinding,
    (GLuint vaobj, GLuint attribindex, GLuint bindingindex)) {
  GLVertexArrayObject *vao = dsa_vao(vaobj);
  if (!vao)
    return;
  if (attribindex >= MAX_GENERIC_VERTEX_ATTRIBS ||
      bindingindex >= MAX_GENERIC_VERTEX_ATTRIBS) {
    gd_api_error(GL_INVALID_VALUE);
    return;
  }
  GLVertexAttrib *a = &vao->attribs[GENERIC_VERTEX_ARRAY_INDEX + attribindex];
  a->bindingIndex = bindingindex;
  a->separateBinding = true;
  gd_vertex_refresh_binding(vao, bindingindex);
}
API(void, glVertexArrayBindingDivisor,
    (GLuint vaobj, GLuint bindingindex, GLuint divisor)) {
  GLVertexArrayObject *vao = dsa_vao(vaobj);
  if (!vao)
    return;
  if (bindingindex >= MAX_GENERIC_VERTEX_ATTRIBS) {
    gd_api_error(GL_INVALID_VALUE);
    return;
  }
  vao->bindings[bindingindex].divisor = divisor;
  gd_vertex_refresh_binding(vao, bindingindex);
}
static void dsa_attrib_format(GLuint vaobj, GLuint index, GLint size,
                              GLenum type, GLboolean normalized,
                              GLuint relativeOffset, bool integer) {
  GLVertexArrayObject *vao = dsa_vao(vaobj);
  if (!vao)
    return;
  if (index >= MAX_GENERIC_VERTEX_ATTRIBS || size < 1 || size > 4 ||
      relativeOffset > 2047) {
    gd_api_error(GL_INVALID_VALUE);
    return;
  }
  bool integral = type == GL_BYTE || type == GL_UNSIGNED_BYTE ||
                  type == GL_SHORT || type == GL_UNSIGNED_SHORT ||
                  type == GL_INT || type == GL_UNSIGNED_INT;
  if (!integral && (integer || (type != GL_FLOAT && type != GL_HALF_FLOAT &&
                                type != GL_FIXED && type != GL_DOUBLE))) {
    gd_api_error(GL_INVALID_ENUM);
    return;
  }
  GLVertexAttrib *a = &vao->attribs[GENERIC_VERTEX_ARRAY_INDEX + index];
  if (!a->separateBinding)
    a->bindingIndex = index;
  a->size = size;
  a->type = type;
  a->integer = integer;
  a->normalized = normalized;
  a->relativeOffset = relativeOffset;
  a->separateBinding = true;
  gd_vertex_refresh_binding(vao, a->bindingIndex);
}
API(void, glVertexArrayAttribFormat,
    (GLuint vaobj, GLuint attribindex, GLint size, GLenum type,
     GLboolean normalized, GLuint relativeoffset)) {
  dsa_attrib_format(vaobj, attribindex, size, type, normalized, relativeoffset,
                    false);
}
API(void, glVertexArrayAttribIFormat,
    (GLuint vaobj, GLuint attribindex, GLint size, GLenum type,
     GLuint relativeoffset)) {
  dsa_attrib_format(vaobj, attribindex, size, type, GL_FALSE, relativeoffset,
                    true);
}
API(void, glVertexArrayAttribLFormat,
    (GLuint vaobj, GLuint attribindex, GLint size, GLenum type,
     GLuint relativeoffset)) {
  /* Double precision shader attributes require ARB_vertex_attrib_64bit, which
   * this GLES backend does not advertise. Never silently truncate to float. */
  if (dsa_vao(vaobj))
    gd_api_error(GL_INVALID_ENUM);
}
API(void, glVertexArrayElementBuffer, (GLuint vaobj, GLuint buffer)) {
  GLVertexArrayObject *vao = dsa_vao(vaobj);
  if (!vao)
    return;
  if (buffer && !glIsBuffer(buffer)) {
    gd_api_error(GL_INVALID_OPERATION);
    return;
  }
  GLVertexArrayObject *saved = currentRenderer->clientState.vao;
  GLint nativeSaved;
  glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING, &nativeSaved);
  currentRenderer->clientState.vao = vao;
  GLBuffer_bind(GL_ELEMENT_ARRAY_BUFFER, buffer);
  currentRenderer->clientState.vao = saved;
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, nativeSaved);
}
API(void, glGetVertexArrayiv, (GLuint vaobj, GLenum pname, GLint *param)) {
  GLVertexArrayObject *vao = dsa_vao(vaobj);
  if (!vao)
    return;
  if (pname != GL_ELEMENT_ARRAY_BUFFER_BINDING) {
    gd_api_error(GL_INVALID_ENUM);
    return;
  }
  *param = vao->buffer[1] ? vao->buffer[1]->id : 0;
}
API(void, glGetVertexArrayIndexediv,
    (GLuint vaobj, GLuint index, GLenum pname, GLint *param)) {
  GLVertexArrayObject *vao = dsa_vao(vaobj);
  if (!vao)
    return;
  if (index >= MAX_GENERIC_VERTEX_ATTRIBS) {
    gd_api_error(GL_INVALID_VALUE);
    return;
  }
  GLVertexAttrib *a = &vao->attribs[GENERIC_VERTEX_ARRAY_INDEX + index];
  switch (pname) {
  case GL_VERTEX_ATTRIB_ARRAY_ENABLED:
    *param = a->state != 0;
    break;
  case GL_VERTEX_ATTRIB_ARRAY_SIZE:
    *param = a->size ? a->size : 4;
    break;
  case GL_VERTEX_ATTRIB_ARRAY_TYPE:
    *param = a->type ? a->type : GL_FLOAT;
    break;
  case GL_VERTEX_ATTRIB_ARRAY_NORMALIZED:
    *param = a->normalized;
    break;
  case GL_VERTEX_ATTRIB_ARRAY_INTEGER:
    *param = a->integer;
    break;
  case GL_VERTEX_ATTRIB_ARRAY_STRIDE:
    *param = a->declaredStride;
    break;
  case GL_VERTEX_ATTRIB_ARRAY_DIVISOR:
    *param = a->divisor;
    break;
  case GL_VERTEX_ATTRIB_ARRAY_LONG:
    *param = GL_FALSE;
    break;
  case GL_VERTEX_ATTRIB_RELATIVE_OFFSET:
    *param = a->relativeOffset;
    break;
  case GL_VERTEX_ATTRIB_BINDING:
    *param = a->separateBinding ? a->bindingIndex : index;
    break;
  case GL_VERTEX_BINDING_DIVISOR:
    *param = vao->bindings[index].divisor;
    break;
  case GL_VERTEX_BINDING_BUFFER:
    *param = vao->bindings[index].buffer;
    break;
  case GL_VERTEX_BINDING_STRIDE:
    *param = vao->bindings[index].stride;
    break;
  default:
    gd_api_error(GL_INVALID_ENUM);
    break;
  }
}
API(void, glGetVertexArrayIndexed64iv,
    (GLuint vaobj, GLuint index, GLenum pname, GLint64 *param)) {
  GLVertexArrayObject *vao = dsa_vao(vaobj);
  if (!vao)
    return;
  if (index >= MAX_GENERIC_VERTEX_ATTRIBS) {
    gd_api_error(GL_INVALID_VALUE);
    return;
  }
  if (pname != GL_VERTEX_BINDING_OFFSET) {
    gd_api_error(GL_INVALID_ENUM);
    return;
  }
  *param = vao->bindings[index].offset;
}

extern void front_glCompressedTexSubImage2D(
    GLenum target, GLint level, GLint xoffset, GLint yoffset, GLsizei width,
    GLsizei height, GLenum format, GLsizei imageSize,
    const void *data) __asm__("glCompressedTexSubImage2D");
extern void
front_glCopyTexSubImage2D(GLenum target, GLint level, GLint xoffset,
                          GLint yoffset, GLint x, GLint y, GLsizei width,
                          GLsizei height) __asm__("glCopyTexSubImage2D");
extern void
front_glCopyTexSubImage3D(GLenum target, GLint level, GLint xoffset,
                          GLint yoffset, GLint zoffset, GLint x, GLint y,
                          GLsizei width,
                          GLsizei height) __asm__("glCopyTexSubImage3D");
extern void front_glGenerateMipmap(GLenum target) __asm__("glGenerateMipmap");
extern void front_glGetTexLevelParameterfv(
    GLenum target, GLint level, GLenum pname,
    GLfloat *params) __asm__("glGetTexLevelParameterfv");
extern void front_glGetTexLevelParameteriv(
    GLenum target, GLint level, GLenum pname,
    GLint *params) __asm__("glGetTexLevelParameteriv");
extern void
front_glGetTexParameterIiv(GLenum target, GLenum pname,
                           GLint *params) __asm__("glGetTexParameterIiv");
extern void
front_glGetTexParameterIuiv(GLenum target, GLenum pname,
                            GLuint *params) __asm__("glGetTexParameterIuiv");
extern void
front_glGetTexParameterfv(GLenum target, GLenum pname,
                          GLfloat *params) __asm__("glGetTexParameterfv");
extern void
front_glGetTexParameteriv(GLenum target, GLenum pname,
                          GLint *params) __asm__("glGetTexParameteriv");
extern void front_glTexBuffer(GLenum target, GLenum internalformat,
                              GLuint buffer) __asm__("glTexBuffer");
extern void front_glTexBufferRange(GLenum target, GLenum internalformat,
                                   GLuint buffer, GLintptr offset,
                                   GLsizeiptr size) __asm__("glTexBufferRange");
extern void
front_glTexParameterIiv(GLenum target, GLenum pname,
                        const GLint *params) __asm__("glTexParameterIiv");
extern void
front_glTexParameterIuiv(GLenum target, GLenum pname,
                         const GLuint *params) __asm__("glTexParameterIuiv");
extern void front_glTexParameterf(GLenum target, GLenum pname,
                                  GLfloat param) __asm__("glTexParameterf");
extern void
front_glTexParameterfv(GLenum target, GLenum pname,
                       const GLfloat *params) __asm__("glTexParameterfv");
extern void front_glTexParameteri(GLenum target, GLenum pname,
                                  GLint param) __asm__("glTexParameteri");
extern void
front_glTexParameteriv(GLenum target, GLenum pname,
                       const GLint *params) __asm__("glTexParameteriv");
extern void front_glTexStorage2D(GLenum target, GLsizei levels,
                                 GLenum internalformat, GLsizei width,
                                 GLsizei height) __asm__("glTexStorage2D");
extern void front_glTexStorage2DMultisample(
    GLenum target, GLsizei samples, GLenum internalformat, GLsizei width,
    GLsizei height,
    GLboolean fixedsamplelocations) __asm__("glTexStorage2DMultisample");
extern void front_glTexStorage3D(GLenum target, GLsizei levels,
                                 GLenum internalformat, GLsizei width,
                                 GLsizei height,
                                 GLsizei depth) __asm__("glTexStorage3D");
extern void front_glTexStorage3DMultisample(
    GLenum target, GLsizei samples, GLenum internalformat, GLsizei width,
    GLsizei height, GLsizei depth,
    GLboolean fixedsamplelocations) __asm__("glTexStorage3DMultisample");
extern void
front_glTexSubImage1D(GLenum target, GLint level, GLint xoffset, GLsizei width,
                      GLenum format, GLenum type,
                      const void *pixels) __asm__("glTexSubImage1D");
extern void
front_glTexSubImage2D(GLenum target, GLint level, GLint xoffset, GLint yoffset,
                      GLsizei width, GLsizei height, GLenum format, GLenum type,
                      const void *pixels) __asm__("glTexSubImage2D");

extern void front_glTexStorage3D(GLenum, GLsizei, GLenum, GLsizei, GLsizei,
                                 GLsizei) __asm__("glTexStorage3D");
typedef struct {
  GLTexture *old;
  GLenum target;
} DSATexture;
static bool dsa_texture_begin(GLuint name, DSATexture *saved) {
  if(!currentRenderer)return false;
  GLTexture *t = GLTexture_get(name);
  if (!name || !t->id || !t->bound) {
    gd_api_error(GL_INVALID_OPERATION);
    return false;
  }
  saved->target = t->logicalTarget ? t->logicalTarget : t->type;
  unsigned index=indexOfGLTarget(saved->target);
  if(!gd_dsa_enter(GD_DSA_TEXTURE<<index))return false;
  currentRenderer->dsaTextureTarget[index]=parseTexTarget(saved->target);
  saved->old = GLTexture_getBound(saved->target);
  GLTexture_bind(saved->target, name);
  return true;
}
static void dsa_texture_end(const DSATexture *saved) {
  unsigned index=indexOfGLTarget(saved->target);
  GLX_CONTEXT_LOCK();
  currentRenderer->clientState.texture[currentRenderer->clientState.activeTexture][index]=saved->old;
  GLX_CONTEXT_UNLOCK();
  gd_dsa_leave(GD_DSA_TEXTURE<<index);
}
static bool dsa_texture_target(GLenum target) {
  switch (target) {
  case GL_TEXTURE_1D:
  case GL_TEXTURE_2D:
  case GL_TEXTURE_3D:
  case GL_TEXTURE_1D_ARRAY:
  case GL_TEXTURE_2D_ARRAY:
  case GL_TEXTURE_RECTANGLE:
  case GL_TEXTURE_CUBE_MAP:
  case GL_TEXTURE_CUBE_MAP_ARRAY:
  case GL_TEXTURE_BUFFER:
  case GL_TEXTURE_2D_MULTISAMPLE:
  case GL_TEXTURE_2D_MULTISAMPLE_ARRAY:
    return true;
  default:
    return false;
  }
}
API(void, glCreateTextures, (GLenum target, GLsizei n, GLuint *textures)) {
  if (!gd_api_state_change())
    return;
  if (!dsa_texture_target(target)) {
    gd_api_error(GL_INVALID_ENUM);
    return;
  }
  if (n < 0) {
    gd_api_error(GL_INVALID_VALUE);
    return;
  }
  GLTexture *old = GLTexture_getBound(target);
  for (GLsizei i = 0; i < n; i++) {
    textures[i] = GLTexture_create();
    GLTexture_bind(target, textures[i]);
  }
  GLTexture_bind(old && old->logicalTarget ? old->logicalTarget : target,
                 old ? old->name : 0);
}

API(void, glBindTextureUnit, (GLuint unit, GLuint texture)) {
  if (!gd_api_state_change())
    return;
  if (unit >= currentRenderer->textureUnitCount) {
    gd_api_error(GL_INVALID_VALUE);
    return;
  }
  GLTexture *t = texture ? GLTexture_get(texture) : NULL;
  if (texture && (!t->id || !t->bound)) {
    gd_api_error(GL_INVALID_OPERATION);
    return;
  }
  GLuint active = currentRenderer->clientState.activeTexture;
  GLTexture_setActiveUnit(GL_TEXTURE0 + unit);
  if (t)
    GLTexture_bind(t->logicalTarget ? t->logicalTarget : t->type, texture);
  else
    for (unsigned k = 0; k < MAX_TEXTURE_TARGETS; k++)
      GLTexture_bind(getTexTargetAt(k), 0);
  GLTexture_setActiveUnit(GL_TEXTURE0 + active);
}

API(void, glTextureParameteri, (GLuint texture, GLenum pname, GLint param)) {
  DSATexture saved;
  if (!dsa_texture_begin(texture, &saved))
    return;
  front_glTexParameteri(saved.target, pname, param);
  dsa_texture_end(&saved);
}

API(void, glTextureParameterf, (GLuint texture, GLenum pname, GLfloat param)) {
  DSATexture saved;
  if (!dsa_texture_begin(texture, &saved))
    return;
  front_glTexParameterf(saved.target, pname, param);
  dsa_texture_end(&saved);
}

API(void, glTextureParameteriv,
    (GLuint texture, GLenum pname, const GLint *param)) {
  DSATexture saved;
  if (!dsa_texture_begin(texture, &saved))
    return;
  front_glTexParameteriv(saved.target, pname, param);
  dsa_texture_end(&saved);
}

API(void, glTextureParameterfv,
    (GLuint texture, GLenum pname, const GLfloat *param)) {
  DSATexture saved;
  if (!dsa_texture_begin(texture, &saved))
    return;
  front_glTexParameterfv(saved.target, pname, param);
  dsa_texture_end(&saved);
}

API(void, glTextureParameterIiv,
    (GLuint texture, GLenum pname, const GLint *params)) {
  DSATexture saved;
  if (!dsa_texture_begin(texture, &saved))
    return;
  front_glTexParameterIiv(parseTexTarget(saved.target), pname, params);
  dsa_texture_end(&saved);
}

API(void, glTextureParameterIuiv,
    (GLuint texture, GLenum pname, const GLuint *params)) {
  DSATexture saved;
  if (!dsa_texture_begin(texture, &saved))
    return;
  front_glTexParameterIuiv(parseTexTarget(saved.target), pname, params);
  dsa_texture_end(&saved);
}

API(void, glGetTextureParameteriv,
    (GLuint texture, GLenum pname, GLint *params)) {
  DSATexture saved;
  if (!dsa_texture_begin(texture, &saved))
    return;
  front_glGetTexParameteriv(saved.target, pname, params);
  dsa_texture_end(&saved);
}

API(void, glGetTextureParameterfv,
    (GLuint texture, GLenum pname, GLfloat *params)) {
  DSATexture saved;
  if (!dsa_texture_begin(texture, &saved))
    return;
  front_glGetTexParameterfv(saved.target, pname, params);
  dsa_texture_end(&saved);
}

API(void, glGetTextureParameterIiv,
    (GLuint texture, GLenum pname, GLint *params)) {
  DSATexture saved;
  if (!dsa_texture_begin(texture, &saved))
    return;
  front_glGetTexParameterIiv(parseTexTarget(saved.target), pname, params);
  dsa_texture_end(&saved);
}

API(void, glGetTextureParameterIuiv,
    (GLuint texture, GLenum pname, GLuint *params)) {
  DSATexture saved;
  if (!dsa_texture_begin(texture, &saved))
    return;
  front_glGetTexParameterIuiv(parseTexTarget(saved.target), pname, params);
  dsa_texture_end(&saved);
}

API(void, glGetTextureLevelParameteriv,
    (GLuint texture, GLint level, GLenum pname, GLint *params)) {
  DSATexture saved;
  if (!dsa_texture_begin(texture, &saved))
    return;
  front_glGetTexLevelParameteriv((saved.target == GL_TEXTURE_CUBE_MAP
                                      ? GL_TEXTURE_CUBE_MAP_POSITIVE_X
                                      : saved.target),
                                 level, pname, params);
  dsa_texture_end(&saved);
}

API(void, glGetTextureLevelParameterfv,
    (GLuint texture, GLint level, GLenum pname, GLfloat *params)) {
  DSATexture saved;
  if (!dsa_texture_begin(texture, &saved))
    return;
  front_glGetTexLevelParameterfv((saved.target == GL_TEXTURE_CUBE_MAP
                                      ? GL_TEXTURE_CUBE_MAP_POSITIVE_X
                                      : saved.target),
                                 level, pname, params);
  dsa_texture_end(&saved);
}

API(void, glTextureStorage2D,
    (GLuint texture, GLsizei levels, GLenum internalformat, GLsizei width,
     GLsizei height)) {
  DSATexture saved;
  if (!dsa_texture_begin(texture, &saved))
    return;
  if (saved.target == GL_TEXTURE_1D_ARRAY)
    front_glTexStorage3D(GL_TEXTURE_2D_ARRAY, levels, internalformat, width, 1,
                         height);
  else if (saved.target == GL_TEXTURE_RECTANGLE && levels != 1)
    gd_api_error(GL_INVALID_OPERATION);
  else
    front_glTexStorage2D(saved.target, levels, internalformat, width, height);
  dsa_texture_end(&saved);
}

API(void, glTextureStorage3D,
    (GLuint texture, GLsizei levels, GLenum internalformat, GLsizei width,
     GLsizei height, GLsizei depth)) {
  DSATexture saved;
  if (!dsa_texture_begin(texture, &saved))
    return;
  front_glTexStorage3D(saved.target, levels, internalformat, width, height,
                       depth);
  dsa_texture_end(&saved);
}

API(void, glTextureStorage2DMultisample,
    (GLuint texture, GLsizei samples, GLenum internalformat, GLsizei width,
     GLsizei height, GLboolean fixedsamplelocations)) {
  DSATexture saved;
  if (!dsa_texture_begin(texture, &saved))
    return;
  gd_invalidate_resolve_metadata();
  glTexStorage2DMultisample(saved.target, samples, internalformat, width,
                            height, fixedsamplelocations);
  dsa_texture_end(&saved);
}

API(void, glTextureStorage3DMultisample,
    (GLuint texture, GLsizei samples, GLenum internalformat, GLsizei width,
     GLsizei height, GLsizei depth, GLboolean fixedsamplelocations)) {
  DSATexture saved;
  if (!dsa_texture_begin(texture, &saved))
    return;
  front_glTexStorage3DMultisample(saved.target, samples, internalformat, width,
                                  height, depth, fixedsamplelocations);
  dsa_texture_end(&saved);
}

API(void, glTextureBuffer,
    (GLuint texture, GLenum internalformat, GLuint buffer)) {
  DSATexture saved;
  if (!dsa_texture_begin(texture, &saved))
    return;
  front_glTexBuffer(saved.target, internalformat, buffer);
  dsa_texture_end(&saved);
}

API(void, glTextureBufferRange,
    (GLuint texture, GLenum internalformat, GLuint buffer, GLintptr offset,
     GLsizeiptr size)) {
  DSATexture saved;
  if (!dsa_texture_begin(texture, &saved))
    return;
  front_glTexBufferRange(saved.target, internalformat, buffer, offset, size);
  dsa_texture_end(&saved);
}

API(void, glGenerateTextureMipmap, (GLuint texture)) {
  DSATexture saved;
  if (!dsa_texture_begin(texture, &saved))
    return;
  if (saved.target == GL_TEXTURE_RECTANGLE ||
      saved.target == GL_TEXTURE_BUFFER ||
      saved.target == GL_TEXTURE_2D_MULTISAMPLE ||
      saved.target == GL_TEXTURE_2D_MULTISAMPLE_ARRAY)
    gd_api_error(GL_INVALID_OPERATION);
  else
    front_glGenerateMipmap(saved.target);
  dsa_texture_end(&saved);
}

API(void, glTextureSubImage1D,
    (GLuint texture, GLint level, GLint xoffset, GLsizei width, GLenum format,
     GLenum type, const void *pixels)) {
  DSATexture saved;
  if (!dsa_texture_begin(texture, &saved))
    return;
  front_glTexSubImage1D(saved.target, level, xoffset, width, format, type,
                        pixels);
  dsa_texture_end(&saved);
}

API(void, glTextureSubImage2D,
    (GLuint texture, GLint level, GLint xoffset, GLint yoffset, GLsizei width,
     GLsizei height, GLenum format, GLenum type, const void *pixels)) {
  DSATexture saved;
  if (!dsa_texture_begin(texture, &saved))
    return;
  front_glTexSubImage2D(saved.target, level, xoffset, yoffset, width, height,
                        format, type, pixels);
  dsa_texture_end(&saved);
}

API(void, glCompressedTextureSubImage2D,
    (GLuint texture, GLint level, GLint xoffset, GLint yoffset, GLsizei width,
     GLsizei height, GLenum format, GLsizei imageSize, const void *data)) {
  DSATexture saved;
  if (!dsa_texture_begin(texture, &saved))
    return;
  front_glCompressedTexSubImage2D(saved.target, level, xoffset, yoffset, width,
                                  height, format, imageSize, data);
  dsa_texture_end(&saved);
}

API(void, glCopyTextureSubImage2D,
    (GLuint texture, GLint level, GLint xoffset, GLint yoffset, GLint x,
     GLint y, GLsizei width, GLsizei height)) {
  DSATexture saved;
  if (!dsa_texture_begin(texture, &saved))
    return;
  front_glCopyTexSubImage2D(parseTexTarget(saved.target), level, xoffset,
                            yoffset, x, y, width, height);
  dsa_texture_end(&saved);
}

API(void, glTextureStorage1D,
    (GLuint texture, GLsizei levels, GLenum internalformat, GLsizei width)) {
  DSATexture saved;
  if (!dsa_texture_begin(texture, &saved))
    return;
  if (saved.target != GL_TEXTURE_1D)
    gd_api_error(GL_INVALID_OPERATION);
  else
    front_glTexStorage2D(GL_TEXTURE_1D, levels, internalformat, width, 1);
  dsa_texture_end(&saved);
}

API(void, glCopyTextureSubImage1D,
    (GLuint texture, GLint level, GLint xoffset, GLint x, GLint y,
     GLsizei width)) {
  DSATexture saved;
  if (!dsa_texture_begin(texture, &saved))
    return;
  if (saved.target != GL_TEXTURE_1D)
    gd_api_error(GL_INVALID_OPERATION);
  else
    front_glCopyTexSubImage2D(GL_TEXTURE_2D, level, xoffset, 0, x, y, width, 1);
  dsa_texture_end(&saved);
}

API(void, glCompressedTextureSubImage1D,
    (GLuint texture, GLint level, GLint xoffset, GLsizei width, GLenum format,
     GLsizei imageSize, const void *data)) {
  DSATexture saved;
  if (!dsa_texture_begin(texture, &saved))
    return;
  if (saved.target != GL_TEXTURE_1D)
    gd_api_error(GL_INVALID_OPERATION);
  else
    front_glCompressedTexSubImage2D(GL_TEXTURE_2D, level, xoffset, 0, width, 1,
                                    format, imageSize, data);
  dsa_texture_end(&saved);
}

API(void, glCopyTextureSubImage3D,
    (GLuint texture, GLint level, GLint xoffset, GLint yoffset, GLint zoffset,
     GLint x, GLint y, GLsizei width, GLsizei height)) {
  DSATexture saved;
  if (!dsa_texture_begin(texture, &saved))
    return;
  if (saved.target == GL_TEXTURE_CUBE_MAP) {
    if (zoffset < 0 || zoffset >= 6)
      gd_api_error(GL_INVALID_VALUE);
    else
      front_glCopyTexSubImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + zoffset, level,
                                xoffset, yoffset, x, y, width, height);
  } else
    front_glCopyTexSubImage3D(parseTexTarget(saved.target), level, xoffset,
                              yoffset, zoffset, x, y, width, height);
  dsa_texture_end(&saved);
}

typedef struct {
  GLint binding;
  bool resume, changed;
} DSAXfb;
static bool dsa_xfb_begin(GLuint xfb, DSAXfb *saved) {
  if (!gd_api_state_change())
    return false;
  if (xfb && !glIsTransformFeedback(xfb)) {
    gd_api_error(GL_INVALID_OPERATION);
    return false;
  }
  glGetIntegerv(GL_TRANSFORM_FEEDBACK_BINDING, &saved->binding);
  GLboolean active, paused;
  glGetBooleanv(GL_TRANSFORM_FEEDBACK_ACTIVE, &active);
  glGetBooleanv(GL_TRANSFORM_FEEDBACK_PAUSED, &paused);
  saved->changed = xfb != (GLuint)saved->binding;
  saved->resume = active && !paused && saved->changed;
  if (saved->resume)
    glPauseTransformFeedback();
  if (xfb != (GLuint)saved->binding)
    glBindTransformFeedback(GL_TRANSFORM_FEEDBACK, xfb);
  return true;
}
static void dsa_xfb_end(const DSAXfb *saved) {
  if (saved->changed)
    glBindTransformFeedback(GL_TRANSFORM_FEEDBACK, saved->binding);
  if (saved->resume)
    glResumeTransformFeedback();
}
API(void, glCreateSamplers, (GLsizei n, GLuint *samplers)) {
  if (!gd_api_state_change())
    return;
  glGenSamplers(n, samplers);
}

API(void, glCreateProgramPipelines, (GLsizei n, GLuint *pipelines)) {
  if (!gd_api_state_change())
    return;
  if (n < 0) {
    gd_api_error(GL_INVALID_VALUE);
    return;
  }
  GLint saved;
  glGetIntegerv(GL_PROGRAM_PIPELINE_BINDING, &saved);
  glGenProgramPipelines(n, pipelines);
  for (GLsizei i = 0; i < n; i++)
    glBindProgramPipeline(pipelines[i]);
  glBindProgramPipeline(saved);
}

API(void, glCreateTransformFeedbacks, (GLsizei n, GLuint *ids)) {
  if (!gd_api_state_change())
    return;
  if (n < 0) {
    gd_api_error(GL_INVALID_VALUE);
    return;
  }
  GLboolean active, paused;
  GLint saved;
  glGetBooleanv(GL_TRANSFORM_FEEDBACK_ACTIVE, &active);
  glGetBooleanv(GL_TRANSFORM_FEEDBACK_PAUSED, &paused);
  bool resume = active && !paused;
  if (resume)
    glPauseTransformFeedback();
  glGetIntegerv(GL_TRANSFORM_FEEDBACK_BINDING, &saved);
  glGenTransformFeedbacks(n, ids);
  for (GLsizei i = 0; i < n; i++)
    glBindTransformFeedback(GL_TRANSFORM_FEEDBACK, ids[i]);
  glBindTransformFeedback(GL_TRANSFORM_FEEDBACK, saved);
  if (resume)
    glResumeTransformFeedback();
}

API(void, glTransformFeedbackBufferBase,
    (GLuint xfb, GLuint index, GLuint buffer)) {
  DSAXfb saved;
  if (!dsa_xfb_begin(xfb, &saved))
    return;
  if (buffer && !glIsBuffer(buffer)) {
    gd_api_error(GL_INVALID_VALUE);
    dsa_xfb_end(&saved);
    return;
  }
  GLint old;
  glGetIntegerv(GL_TRANSFORM_FEEDBACK_BUFFER_BINDING, &old);
  glBindBufferBase(GL_TRANSFORM_FEEDBACK_BUFFER, index, buffer);
  glBindBuffer(GL_TRANSFORM_FEEDBACK_BUFFER, old);
  dsa_xfb_end(&saved);
}

API(void, glTransformFeedbackBufferRange,
    (GLuint xfb, GLuint index, GLuint buffer, GLintptr offset,
     GLsizeiptr size)) {
  DSAXfb saved;
  if (!dsa_xfb_begin(xfb, &saved))
    return;
  if (buffer && !glIsBuffer(buffer)) {
    gd_api_error(GL_INVALID_VALUE);
    dsa_xfb_end(&saved);
    return;
  }
  GLint old;
  glGetIntegerv(GL_TRANSFORM_FEEDBACK_BUFFER_BINDING, &old);
  glBindBufferRange(GL_TRANSFORM_FEEDBACK_BUFFER, index, buffer, offset, size);
  glBindBuffer(GL_TRANSFORM_FEEDBACK_BUFFER, old);
  dsa_xfb_end(&saved);
}

API(void, glGetTransformFeedbackiv, (GLuint xfb, GLenum pname, GLint *param)) {
  DSAXfb saved;
  if (!dsa_xfb_begin(xfb, &saved))
    return;
  if (pname != GL_TRANSFORM_FEEDBACK_PAUSED &&
      pname != GL_TRANSFORM_FEEDBACK_ACTIVE)
    gd_api_error(GL_INVALID_ENUM);
  else
    glGetIntegerv(pname, param);
  dsa_xfb_end(&saved);
}

API(void, glGetTransformFeedbacki_v,
    (GLuint xfb, GLenum pname, GLuint index, GLint *param)) {
  DSAXfb saved;
  if (!dsa_xfb_begin(xfb, &saved))
    return;
  if (pname != GL_TRANSFORM_FEEDBACK_BUFFER_BINDING)
    gd_api_error(GL_INVALID_ENUM);
  else
    glGetIntegeri_v(pname, index, param);
  dsa_xfb_end(&saved);
}

API(void, glGetTransformFeedbacki64_v,
    (GLuint xfb, GLenum pname, GLuint index, GLint64 *param)) {
  DSAXfb saved;
  if (!dsa_xfb_begin(xfb, &saved))
    return;
  if (pname != GL_TRANSFORM_FEEDBACK_BUFFER_START &&
      pname != GL_TRANSFORM_FEEDBACK_BUFFER_SIZE)
    gd_api_error(GL_INVALID_ENUM);
  else
    glGetInteger64i_v(pname, index, param);
  dsa_xfb_end(&saved);
}

API(void, glCreateQueries, (GLenum target, GLsizei n, GLuint *ids)) {
  if (!gd_api_state_change())
    return;
  if (n < 0) {
    gd_api_error(GL_INVALID_VALUE);
    return;
  }
  switch (target) {
  case GL_SAMPLES_PASSED:
  case GL_ANY_SAMPLES_PASSED:
  case GL_ANY_SAMPLES_PASSED_CONSERVATIVE:
  case GL_TRANSFORM_FEEDBACK_PRIMITIVES_WRITTEN:
  case GL_PRIMITIVES_GENERATED:
    break;
  case GL_TIMESTAMP:
  case GL_TIME_ELAPSED:
    if (!currentRenderer->host.timerQuery) {
      gd_api_error(GL_INVALID_ENUM);
      return;
    }
    break;
  default:
    gd_api_error(GL_INVALID_ENUM);
    return;
  }
  glGenQueries(n, ids);
  for (GLsizei i = 0; i < n; i++) {
    if (!ids[i])
      continue;
    GDNamedQuery *query = calloc(1, sizeof(*query));
    if (!query) {
      gd_api_error(GL_OUT_OF_MEMORY);
      continue;
    }
    query->target = target;
    SparseArray_put(&currentRenderer->namedQueries, ids[i], query);
  }
}

extern void front_glGetQueryObjectiv(GLuint, GLenum,
                                     GLint *) __asm__("glGetQueryObjectiv");
extern void front_glGetQueryObjectuiv(GLuint, GLenum,
                                      GLuint *) __asm__("glGetQueryObjectuiv");
extern void
front_glGetQueryObjecti64v(GLuint, GLenum,
                           GLint64 *) __asm__("glGetQueryObjecti64v");
extern void
front_glGetQueryObjectui64v(GLuint, GLenum,
                            GLuint64 *) __asm__("glGetQueryObjectui64v");
static bool dsa_query_buffer_begin(GLuint id, GLuint buffer, GLenum pname,
                                   GLintptr offset, size_t size, GLuint *saved,
                                   GLenum *queryName) {
  if (!gd_api_state_change())
    return false;
  if (pname != GL_QUERY_RESULT && pname != GL_QUERY_RESULT_AVAILABLE &&
      pname != GL_QUERY_RESULT_NO_WAIT && pname != GL_QUERY_TARGET) {
    gd_api_error(GL_INVALID_ENUM);
    return false;
  }
  if (!gd_query_readable(id, pname))
    return false;
  GDNamedQuery *named = SparseArray_get(&currentRenderer->namedQueries, id);
  if ((!glIsQuery(id) && !named) || (named && !named->target)) {
    gd_api_error(GL_INVALID_OPERATION);
    return false;
  }
  GLBuffer *b = SparseArray_get(currentRenderer->clientState.buffers, buffer);
  if (!glIsBuffer(buffer) || !b) {
    gd_api_error(GL_INVALID_OPERATION);
    return false;
  }
  if (offset < 0) {
    gd_api_error(GL_INVALID_VALUE);
    return false;
  }
  if ((uint64_t)offset > (uint64_t)b->size ||
      size > (uint64_t)b->size - (uint64_t)offset) {
    gd_api_error(GL_INVALID_OPERATION);
    return false;
  }
  if (pname == GL_QUERY_RESULT_NO_WAIT) {
    GLuint ready = GL_FALSE;
    front_glGetQueryObjectuiv(id, GL_QUERY_RESULT_AVAILABLE, &ready);
    if (!ready)
      return false;
    pname = GL_QUERY_RESULT;
  }
  *queryName = pname;
  return dsa_buffer_begin(buffer, saved);
}

API(void, glGetQueryBufferObjectiv,
    (GLuint id, GLuint buffer, GLenum pname, GLintptr offset)) {
  GLuint saved;
  GLenum queryName;
  if (!dsa_query_buffer_begin(id, buffer, pname, offset, sizeof(GLint), &saved,
                              &queryName))
    return;
  GLint value = 0;
  front_glGetQueryObjectiv(id, queryName, &value);
  front_glBufferSubData(GL_COPY_WRITE_BUFFER, offset, sizeof(value), &value);
  dsa_buffer_end(saved);
}

API(void, glGetQueryBufferObjectuiv,
    (GLuint id, GLuint buffer, GLenum pname, GLintptr offset)) {
  GLuint saved;
  GLenum queryName;
  if (!dsa_query_buffer_begin(id, buffer, pname, offset, sizeof(GLuint), &saved,
                              &queryName))
    return;
  GLuint value = 0;
  front_glGetQueryObjectuiv(id, queryName, &value);
  front_glBufferSubData(GL_COPY_WRITE_BUFFER, offset, sizeof(value), &value);
  dsa_buffer_end(saved);
}

API(void, glGetQueryBufferObjecti64v,
    (GLuint id, GLuint buffer, GLenum pname, GLintptr offset)) {
  GLuint saved;
  GLenum queryName;
  if (!dsa_query_buffer_begin(id, buffer, pname, offset, sizeof(GLint64),
                              &saved, &queryName))
    return;
  GLint64 value = 0;
  front_glGetQueryObjecti64v(id, queryName, &value);
  front_glBufferSubData(GL_COPY_WRITE_BUFFER, offset, sizeof(value), &value);
  dsa_buffer_end(saved);
}

API(void, glGetQueryBufferObjectui64v,
    (GLuint id, GLuint buffer, GLenum pname, GLintptr offset)) {
  GLuint saved;
  GLenum queryName;
  if (!dsa_query_buffer_begin(id, buffer, pname, offset, sizeof(GLuint64),
                              &saved, &queryName))
    return;
  GLuint64 value = 0;
  front_glGetQueryObjectui64v(id, queryName, &value);
  front_glBufferSubData(GL_COPY_WRITE_BUFFER, offset, sizeof(value), &value);
  dsa_buffer_end(saved);
}

/* GLES has no clear-buffer-storage command. Upload a bounded repeated texel
 * pattern; memory consumption is independent of buffer size and no readback or
 * GPU completion wait is needed. */
typedef struct {
  GLenum format;
  unsigned channels, bits;
  char kind;
} DSAClearFormat;
static const DSAClearFormat dsa_clear_formats[] = {
    {GL_R8, 1, 8, 'n'},        {GL_R16, 1, 16, 'n'},
    {GL_R16F, 1, 16, 'f'},     {GL_R32F, 1, 32, 'f'},
    {GL_R8I, 1, 8, 'i'},       {GL_R16I, 1, 16, 'i'},
    {GL_R32I, 1, 32, 'i'},     {GL_R8UI, 1, 8, 'u'},
    {GL_R16UI, 1, 16, 'u'},    {GL_R32UI, 1, 32, 'u'},
    {GL_RG8, 2, 8, 'n'},       {GL_RG16, 2, 16, 'n'},
    {GL_RG16F, 2, 16, 'f'},    {GL_RG32F, 2, 32, 'f'},
    {GL_RG8I, 2, 8, 'i'},      {GL_RG16I, 2, 16, 'i'},
    {GL_RG32I, 2, 32, 'i'},    {GL_RG8UI, 2, 8, 'u'},
    {GL_RG16UI, 2, 16, 'u'},   {GL_RG32UI, 2, 32, 'u'},
    {GL_RGB32F, 3, 32, 'f'},   {GL_RGB32I, 3, 32, 'i'},
    {GL_RGB32UI, 3, 32, 'u'},  {GL_RGBA8, 4, 8, 'n'},
    {GL_RGBA16, 4, 16, 'n'},   {GL_RGBA16F, 4, 16, 'f'},
    {GL_RGBA32F, 4, 32, 'f'},  {GL_RGBA8I, 4, 8, 'i'},
    {GL_RGBA16I, 4, 16, 'i'},  {GL_RGBA32I, 4, 32, 'i'},
    {GL_RGBA8UI, 4, 8, 'u'},   {GL_RGBA16UI, 4, 16, 'u'},
    {GL_RGBA32UI, 4, 32, 'u'},
};
static unsigned dsa_pixel_bytes(GLenum format, GLenum type) {
  unsigned channels;
  switch (format) {
  case GL_RED:
  case GL_RED_INTEGER:
  case GL_DEPTH_COMPONENT:
  case GL_STENCIL_INDEX:
    channels = 1;
    break;
  case GL_RG:
  case GL_RG_INTEGER:
    channels = 2;
    break;
  case GL_RGB:
  case GL_BGR:
  case GL_RGB_INTEGER:
  case GL_BGR_INTEGER:
    channels = 3;
    break;
  case GL_RGBA:
  case GL_BGRA:
  case GL_RGBA_INTEGER:
  case GL_BGRA_INTEGER:
    channels = 4;
    break;
  case GL_DEPTH_STENCIL:
    channels = 1;
    break;
  default:
    return 0;
  }
  switch (type) {
  case GL_BYTE:
  case GL_UNSIGNED_BYTE:
    return channels;
  case GL_SHORT:
  case GL_UNSIGNED_SHORT:
  case GL_HALF_FLOAT:
    return channels * 2;
  case GL_INT:
  case GL_UNSIGNED_INT:
  case GL_FLOAT:
    return channels * 4;
  case GL_DOUBLE:
    return channels * 8;
  case GL_UNSIGNED_BYTE_3_3_2:
  case GL_UNSIGNED_BYTE_2_3_3_REV:
    return 1;
  case GL_UNSIGNED_SHORT_5_6_5:
  case GL_UNSIGNED_SHORT_5_6_5_REV:
  case GL_UNSIGNED_SHORT_4_4_4_4:
  case GL_UNSIGNED_SHORT_4_4_4_4_REV:
  case GL_UNSIGNED_SHORT_5_5_5_1:
  case GL_UNSIGNED_SHORT_1_5_5_5_REV:
    return 2;
  case GL_UNSIGNED_INT_8_8_8_8:
  case GL_UNSIGNED_INT_8_8_8_8_REV:
  case GL_UNSIGNED_INT_10_10_10_2:
  case GL_UNSIGNED_INT_2_10_10_10_REV:
  case GL_UNSIGNED_INT_24_8:
  case GL_UNSIGNED_INT_10F_11F_11F_REV:
  case GL_UNSIGNED_INT_5_9_9_9_REV:
    return 4;
  case GL_FLOAT_32_UNSIGNED_INT_24_8_REV:
    return 8;
  default:
    return 0;
  }
}
static double dsa_half_to_double(uint16_t h) {
  unsigned exp = (h >> 10) & 31, mant = h & 1023;
  double v = exp == 31 ? (mant ? NAN : INFINITY)
             : exp     ? ldexp(1.0 + (double)mant / 1024, (int)exp - 15)
                       : ldexp((double)mant, -24);
  return h & 0x8000 ? -v : v;
}
static uint16_t dsa_float_to_half(float f) {
  uint32_t u;
  memcpy(&u, &f, 4);
  uint16_t sign = (u >> 16) & 0x8000;
  unsigned exponent = (u >> 23) & 255, mant = u & 0x7fffff;
  if (exponent == 255)
    return sign | 0x7c00 | (mant ? 0x200 : 0);
  int exp = (int)exponent - 127 + 15;
  if (exp >= 31)
    return sign | 0x7c00;
  if (exp <= 0) {
    if (exp < -10)
      return sign;
    mant |= 0x800000;
    unsigned shift = 14 - exp;
    uint32_t rounded = mant + ((1u << (shift - 1)) - 1) + ((mant >> shift) & 1);
    return sign | (rounded >> shift);
  }
  mant += 0xfff + ((mant >> 13) & 1);
  if (mant & 0x800000) {
    mant = 0;
    exp++;
    if (exp >= 31)
      return sign | 0x7c00;
  }
  return sign | (exp << 10) | (mant >> 13);
}
static bool dsa_clear_pattern(GLenum internalformat, GLenum format, GLenum type,
                              const void *data, unsigned char pattern[16],
                              size_t *size) {
  const DSAClearFormat *info = NULL;
  for (unsigned i = 0; i < ARRAY_SIZE(dsa_clear_formats); i++)
    if (dsa_clear_formats[i].format == internalformat)
      info = &dsa_clear_formats[i];
  if (!info) {
    gd_api_error(GL_INVALID_ENUM);
    return false;
  }
  *size = info->channels * info->bits / 8;
  bool integer = format == GL_RED_INTEGER || format == GL_RG_INTEGER ||
                 format == GL_RGB_INTEGER || format == GL_RGBA_INTEGER ||
                 format == GL_BGR_INTEGER || format == GL_BGRA_INTEGER;
  if (integer != (info->kind == 'i' || info->kind == 'u')) {
    gd_api_error(GL_INVALID_OPERATION);
    return false;
  }
  unsigned count;
  switch (format) {
  case GL_RED:
  case GL_RED_INTEGER:
    count = 1;
    break;
  case GL_RG:
  case GL_RG_INTEGER:
    count = 2;
    break;
  case GL_RGB:
  case GL_BGR:
  case GL_RGB_INTEGER:
  case GL_BGR_INTEGER:
    count = 3;
    break;
  case GL_RGBA:
  case GL_BGRA:
  case GL_RGBA_INTEGER:
  case GL_BGRA_INTEGER:
    count = 4;
    break;
  default:
    gd_api_error(GL_INVALID_ENUM);
    return false;
  }
  if (!dsa_pixel_bytes(format, type)) {
    gd_api_error(GL_INVALID_ENUM);
    return false;
  }
  double value[4] = {0, 0, 0, 1};
  unsigned element =
      type == GL_BYTE || type == GL_UNSIGNED_BYTE ? 1
      : type == GL_SHORT || type == GL_UNSIGNED_SHORT || type == GL_HALF_FLOAT
          ? 2
      : type == GL_DOUBLE ? 8
                          : 4;
  if (data)
    for (unsigned i = 0; i < count; i++) {
      const unsigned char *src = (const unsigned char *)data + i * element;
      double v = 0;
      switch (type) {
      case GL_BYTE: {
        int8_t q;
        memcpy(&q, src, 1);
        v = integer ? q : MAX(-1., q / 127.);
        break;
      }
      case GL_UNSIGNED_BYTE: {
        uint8_t q;
        memcpy(&q, src, 1);
        v = integer ? q : q / 255.;
        break;
      }
      case GL_SHORT: {
        int16_t q;
        memcpy(&q, src, 2);
        v = integer ? q : MAX(-1., q / 32767.);
        break;
      }
      case GL_UNSIGNED_SHORT: {
        uint16_t q;
        memcpy(&q, src, 2);
        v = integer ? q : q / 65535.;
        break;
      }
      case GL_INT: {
        int32_t q;
        memcpy(&q, src, 4);
        v = integer ? q : MAX(-1., q / 2147483647.);
        break;
      }
      case GL_UNSIGNED_INT: {
        uint32_t q;
        memcpy(&q, src, 4);
        v = integer ? q : q / 4294967295.;
        break;
      }
      case GL_FLOAT: {
        float q;
        memcpy(&q, src, 4);
        v = q;
        break;
      }
      case GL_DOUBLE:
        memcpy(&v, src, 8);
        break;
      case GL_HALF_FLOAT: {
        uint16_t q;
        memcpy(&q, src, 2);
        v = dsa_half_to_double(q);
        break;
      }
      default:
        gd_api_error(GL_INVALID_ENUM);
        return false;
      }
      value[i] = v;
    }
  if (format == GL_BGR || format == GL_BGRA || format == GL_BGR_INTEGER ||
      format == GL_BGRA_INTEGER) {
    double q = value[0];
    value[0] = value[2];
    value[2] = q;
  }
  memset(pattern, 0, 16);
  if (!data)
    return true;
  for (unsigned i = 0; i < info->channels; i++) {
    double v = value[i];
    if (isnan(v) && info->kind != 'f')
      v = 0;
    unsigned char *dst = pattern + i * info->bits / 8;
    if (info->kind == 'f') {
      float q = v;
      if (info->bits == 32)
        memcpy(dst, &q, 4);
      else {
        uint16_t h = dsa_float_to_half(q);
        memcpy(dst, &h, 2);
      }
    } else if (info->kind == 'n') {
      double top = info->bits == 8 ? 255 : 65535;
      uint32_t q = (uint32_t)floor(MAX(0., MIN(1., v)) * top + 0.5);
      memcpy(dst, &q, info->bits / 8);
    } else if (info->kind == 'u') {
      double top = info->bits == 8    ? 255
                   : info->bits == 16 ? 65535
                                      : 4294967295.;
      uint32_t q = isnan(v) ? 0 : (uint32_t)MAX(0., MIN(top, v));
      memcpy(dst, &q, info->bits / 8);
    } else {
      double low = info->bits == 8    ? -128
                   : info->bits == 16 ? -32768
                                      : -2147483648.;
      double high = info->bits == 8    ? 127
                    : info->bits == 16 ? 32767
                                       : 2147483647.;
      int32_t q = isnan(v) ? 0 : (int32_t)MAX(low, MIN(high, v));
      memcpy(dst, &q, info->bits / 8);
    }
  }
  return true;
}
static void dsa_clear_buffer(GLuint buffer, GLenum internalformat,
                             GLintptr offset, GLsizeiptr size, GLenum format,
                             GLenum type, const void *data, bool entire) {
  GLuint saved;
  if (!dsa_buffer_begin(buffer, &saved))
    return;
  GLBuffer *b = GLBuffer_getBound(GL_COPY_WRITE_BUFFER);
  unsigned char pattern[16];
  size_t texel = 0;
  if (!dsa_clear_pattern(internalformat, format, type, data, pattern, &texel))
    goto done;
  if (entire) {
    offset = 0;
    size = b->size;
  }
  if (offset < 0 || size < 0 || offset > b->size || size > b->size - offset) {
    gd_api_error(GL_INVALID_VALUE);
    goto done;
  }
  if ((uint64_t)offset % texel || (uint64_t)size % texel) {
    gd_api_error(GL_INVALID_VALUE);
    goto done;
  }
  if (!size)
    goto done;
  size_t chunk = 65536 / texel * texel;
  unsigned char *bytes = malloc(chunk);
  if (!bytes) {
    gd_api_error(GL_OUT_OF_MEMORY);
    goto done;
  }
  for (size_t i = 0; i < chunk; i += texel)
    memcpy(bytes + i, pattern, texel);
  for (GLsizeiptr at = 0; at < size;) {
    GLsizeiptr n = MIN((GLsizeiptr)chunk, size - at);
    front_glBufferSubData(GL_COPY_WRITE_BUFFER, offset + at, n, bytes);
    at += n;
  }
  free(bytes);
done:
  dsa_buffer_end(saved);
}
API(void, glClearNamedBufferData,
    (GLuint buffer, GLenum internalformat, GLenum format, GLenum type,
     const void *data)) {
  dsa_clear_buffer(buffer, internalformat, 0, 0, format, type, data, true);
}
API(void, glClearNamedBufferSubData,
    (GLuint buffer, GLenum internalformat, GLintptr offset, GLsizeiptr size,
     GLenum format, GLenum type, const void *data)) {
  dsa_clear_buffer(buffer, internalformat, offset, size, format, type, data,
                   false);
}

extern void front_glTexSubImage3D(GLenum, GLint, GLint, GLint, GLint, GLsizei,
                                  GLsizei, GLsizei, GLenum, GLenum,
                                  const void *) __asm__("glTexSubImage3D");
extern void front_glCompressedTexSubImage3D(
    GLenum, GLint, GLint, GLint, GLint, GLsizei, GLsizei, GLsizei, GLenum,
    GLsizei, const void *) __asm__("glCompressedTexSubImage3D");
extern void front_glGetTexImage(GLenum, GLint, GLenum, GLenum,
                                void *) __asm__("glGetTexImage");
extern void
front_glGetCompressedTexImage(GLenum, GLint,
                              void *) __asm__("glGetCompressedTexImage");
extern void front_glReadPixels(GLint, GLint, GLsizei, GLsizei, GLenum, GLenum,
                               void *) __asm__("glReadPixels");
static bool dsa_image_stride(GLsizei w, GLsizei h, unsigned bytes, bool unpack,
                             bool volume, uint64_t *row, uint64_t *layer,
                             uint64_t *start) {
  GLint alignment, length, rows, cols, imageHeight, images;
  glGetIntegerv(unpack ? GL_UNPACK_ALIGNMENT : GL_PACK_ALIGNMENT, &alignment);
  glGetIntegerv(unpack ? GL_UNPACK_ROW_LENGTH : GL_PACK_ROW_LENGTH, &length);
  glGetIntegerv(unpack ? GL_UNPACK_SKIP_ROWS : GL_PACK_SKIP_ROWS, &rows);
  glGetIntegerv(unpack ? GL_UNPACK_SKIP_PIXELS : GL_PACK_SKIP_PIXELS, &cols);
  if (unpack) {
    glGetIntegerv(GL_UNPACK_IMAGE_HEIGHT, &imageHeight);
    glGetIntegerv(GL_UNPACK_SKIP_IMAGES, &images);
  } else {
    imageHeight = currentRenderer->packImageHeight;
    images = currentRenderer->packSkipImages;
  }
  if (!volume) {
    imageHeight = 0;
    images = 0;
  }
  uint64_t stride = ((uint64_t)(length ? length : w) * bytes + alignment - 1) &
                    ~(uint64_t)(alignment - 1);
  uint64_t imageRows = imageHeight ? imageHeight : h;
  if (imageRows && stride > UINT64_MAX / imageRows)
    return false;
  *row = stride;
  *layer = stride * imageRows;
  if (images && *layer > UINT64_MAX / (unsigned)images)
    return false;
  uint64_t prefix = (uint64_t)rows * stride + (uint64_t)cols * bytes;
  if (UINT64_MAX - prefix < *layer * (unsigned)images)
    return false;
  *start = prefix + *layer * (unsigned)images;
  return true;
}
API(void, glTextureSubImage3D,
    (GLuint texture, GLint level, GLint xoffset, GLint yoffset, GLint zoffset,
     GLsizei width, GLsizei height, GLsizei depth, GLenum format, GLenum type,
     const void *pixels)) {
  DSATexture saved;
  if (!dsa_texture_begin(texture, &saved))
    return;
  if (saved.target != GL_TEXTURE_CUBE_MAP) {
    front_glTexSubImage3D(saved.target, level, xoffset, yoffset, zoffset, width,
                          height, depth, format, type, pixels);
  } else {
    if (zoffset < 0 || depth < 0 || zoffset > 6 || depth > 6 - zoffset) {
      gd_api_error(GL_INVALID_VALUE);
      goto done;
    }
    unsigned bytes = dsa_pixel_bytes(format, type);
    uint64_t row, layer, start;
    if (!bytes) {
      gd_api_error(GL_INVALID_ENUM);
      goto done;
    }
    if (width < 0 || height < 0 ||
        !dsa_image_stride(width, height, bytes, true, true, &row, &layer,
                          &start) ||
        layer > INT_MAX) {
      gd_api_error(GL_INVALID_VALUE);
      goto done;
    }
    GLint skipImages;
    glGetIntegerv(GL_UNPACK_SKIP_IMAGES, &skipImages);
    /* UNPACK rows/pixels are still applied by each 2D frontend. */
    uint64_t imageSkip = (uint64_t)skipImages * layer;
    if ((uint64_t)(uintptr_t)pixels > UINTPTR_MAX - imageSkip ||
        (uint64_t)depth * layer > UINTPTR_MAX - (uintptr_t)pixels - imageSkip) {
      gd_api_error(GL_INVALID_OPERATION);
      goto done;
    }
    for (GLsizei i = 0; i < depth; i++)
      front_glTexSubImage2D(
          GL_TEXTURE_CUBE_MAP_POSITIVE_X + zoffset + i, level, xoffset, yoffset,
          width, height, format, type,
          (const void *)((uintptr_t)pixels + imageSkip + (uint64_t)i * layer));
  }
done:
  dsa_texture_end(&saved);
}
API(void, glCompressedTextureSubImage3D,
    (GLuint texture, GLint level, GLint xoffset, GLint yoffset, GLint zoffset,
     GLsizei width, GLsizei height, GLsizei depth, GLenum format,
     GLsizei imageSize, const void *data)) {
  DSATexture saved;
  if (!dsa_texture_begin(texture, &saved))
    return;
  if (saved.target != GL_TEXTURE_CUBE_MAP) {
    front_glCompressedTexSubImage3D(saved.target, level, xoffset, yoffset,
                                    zoffset, width, height, depth, format,
                                    imageSize, data);
  } else {
    if (zoffset < 0 || depth < 0 || zoffset > 6 || depth > 6 - zoffset ||
        imageSize < 0) {
      gd_api_error(GL_INVALID_VALUE);
      goto done;
    }
    if (!depth)
      goto done;
    if (imageSize % depth) {
      gd_api_error(GL_INVALID_VALUE);
      goto done;
    }
    GLsizei slice = imageSize / depth;
    for (GLsizei i = 0; i < depth; i++)
      front_glCompressedTexSubImage2D(
          GL_TEXTURE_CUBE_MAP_POSITIVE_X + zoffset + i, level, xoffset, yoffset,
          width, height, format, slice,
          (const void *)((uintptr_t)data + (size_t)i * slice));
  }
done:
  dsa_texture_end(&saved);
}
static bool dsa_image_dimensions(GLTexture *texture, GLenum target, GLint level,
                                 GLint *width, GLint *height, GLint *depth) {
  if (level < 0 || level > 30) {
    gd_api_error(GL_INVALID_VALUE);
    return false;
  }
  if (target == GL_TEXTURE_BUFFER || target == GL_TEXTURE_2D_MULTISAMPLE ||
      target == GL_TEXTURE_2D_MULTISAMPLE_ARRAY) {
    gd_api_error(GL_INVALID_OPERATION);
    return false;
  }
  GLenum query = target == GL_TEXTURE_CUBE_MAP ? GL_TEXTURE_CUBE_MAP_POSITIVE_X
                                               : parseTexTarget(target);
  glGetTexLevelParameteriv(query, level, GL_TEXTURE_WIDTH, width);
  glGetTexLevelParameteriv(query, level, GL_TEXTURE_HEIGHT, height);
  *depth = 1;
  if (query == GL_TEXTURE_3D || query == GL_TEXTURE_2D_ARRAY ||
      query == GL_TEXTURE_CUBE_MAP_ARRAY)
    glGetTexLevelParameteriv(query, level, GL_TEXTURE_DEPTH, depth);
  if (target == GL_TEXTURE_CUBE_MAP)
    *depth = 6;
  return true;
}
static bool dsa_readback_size(GLsizei size, uint64_t need, const void *pixels) {
  if (size < 0) {
    gd_api_error(GL_INVALID_VALUE);
    return false;
  }
  if (need > (uint64_t)size) {
    gd_api_error(GL_INVALID_OPERATION);
    return false;
  }
  GLBuffer *pbo = GLBuffer_getBound(GL_PIXEL_PACK_BUFFER);
  if (pbo && ((uintptr_t)pixels > (uint64_t)pbo->size ||
              need > (uint64_t)pbo->size - (uintptr_t)pixels)) {
    gd_api_error(GL_INVALID_OPERATION);
    return false;
  }
  if (!pbo && !pixels && need) {
    gd_api_error(GL_INVALID_OPERATION);
    return false;
  }
  return true;
}
API(void, glGetTextureImage,
    (GLuint texture, GLint level, GLenum format, GLenum type, GLsizei bufSize,
     void *pixels)) {
  DSATexture saved;
  if (!dsa_texture_begin(texture, &saved))
    return;
  GLTexture *t = GLTexture_get(texture);
  GLint w = 0, h = 0, d = 0;
  if (!dsa_image_dimensions(t, saved.target, level, &w, &h, &d))
    goto done;
  unsigned bytes = dsa_pixel_bytes(format, type);
  uint64_t row, layer, start;
  if (!bytes) {
    gd_api_error(GL_INVALID_ENUM);
    goto done;
  }
  if (!w || !h || !d) {
    if (bufSize < 0)
      gd_api_error(GL_INVALID_VALUE);
    goto done;
  }
  bool volume = saved.target == GL_TEXTURE_3D ||
                saved.target == GL_TEXTURE_2D_ARRAY ||
                saved.target == GL_TEXTURE_CUBE_MAP ||
                saved.target == GL_TEXTURE_CUBE_MAP_ARRAY;
  if (!dsa_image_stride(w, h, bytes, false, volume, &row, &layer, &start) ||
      start > INT_MAX || layer > INT_MAX || (uint64_t)d * layer > INT_MAX) {
    gd_api_error(GL_INVALID_OPERATION);
    goto done;
  }
  uint64_t need = start + (uint64_t)(d - 1) * layer + (uint64_t)(h - 1) * row +
                  (uint64_t)w * bytes;
  if (!dsa_readback_size(bufSize, need, pixels))
    goto done;
  /* Existing 2D path preserves BC decoding and desktop pixel conversion. */
  uint64_t imageSkip =
      volume ? (uint64_t)currentRenderer->packSkipImages * layer : 0;
  if (saved.target == GL_TEXTURE_CUBE_MAP || (t->type == GL_TEXTURE_2D)) {
    for (GLint i = 0; i < d; i++)
      front_glGetTexImage(
          saved.target == GL_TEXTURE_CUBE_MAP
              ? GL_TEXTURE_CUBE_MAP_POSITIVE_X + i
              : saved.target,
          level, format, type,
          (void *)((uintptr_t)pixels + imageSkip + (uint64_t)i * layer));
  } else {
    GLint previous = currentRenderer->clientState.framebuffer[2];
    GLuint fb = 0;
    glGenFramebuffers(1, &fb);
    front_glBindFramebuffer(GL_READ_FRAMEBUFFER, fb);
    GLenum attachment = format == GL_DEPTH_COMPONENT ? GL_DEPTH_ATTACHMENT
                        : format == GL_DEPTH_STENCIL
                            ? GL_DEPTH_STENCIL_ATTACHMENT
                        : format == GL_STENCIL_INDEX ? GL_STENCIL_ATTACHMENT
                                                     : GL_COLOR_ATTACHMENT0;
    if (attachment != GL_COLOR_ATTACHMENT0)
      glReadBuffer(GL_NONE);
    GDBCLevel *bc = gd_bc_level(t, parseTexTarget(saved.target), level);
    void *compressed = bc && !bc->decoded ? gd_bc_read(bc) : NULL;
    GLuint temporary = 0;
    if (bc && !bc->decoded && !compressed) {
      gd_api_error(GL_OUT_OF_MEMORY);
      glBindFramebuffer(GL_READ_FRAMEBUFFER, previous);
      currentRenderer->clientState.framebuffer[2] = previous;
      glDeleteFramebuffers(1, &fb);
      goto done;
    }
    if (compressed)
      glGenTextures(1, &temporary);
    for (GLint i = 0; i < d; i++) {
      if (compressed) {
        size_t slice = getCompressedImageSize(bc->format, w, h, 0);
        void *rgba = decompressTexImage2D(
            bc->format, w, h, (char *)compressed + (size_t)i * slice,
            h >= 128 ? gd_decode_pool() : NULL);
        if (!rgba) {
          gd_api_error(GL_OUT_OF_MEMORY);
          break;
        }
        const GLenum names[] = {GL_UNPACK_ALIGNMENT,    GL_UNPACK_ROW_LENGTH,
                                GL_UNPACK_SKIP_PIXELS,  GL_UNPACK_SKIP_ROWS,
                                GL_UNPACK_IMAGE_HEIGHT, GL_UNPACK_SKIP_IMAGES};
        GLint unpack[6], pbo, oldTexture;
        for (unsigned j = 0; j < 6; j++) {
          glGetIntegerv(names[j], &unpack[j]);
          glPixelStorei(names[j], j ? 0 : 1);
        }
        glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &pbo);
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &oldTexture);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
        glBindTexture(GL_TEXTURE_2D, temporary);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA,
                     GL_UNSIGNED_BYTE, rgba);
        glBindTexture(GL_TEXTURE_2D, oldTexture);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, pbo);
        for (unsigned j = 0; j < 6; j++)
          glPixelStorei(names[j], unpack[j]);
        free(rgba);
        glFramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                               GL_TEXTURE_2D, temporary, 0);
      } else
        glFramebufferTextureLayer(GL_READ_FRAMEBUFFER, attachment, t->id, level,
                                  i);
      if (glCheckFramebufferStatus(GL_READ_FRAMEBUFFER) !=
          GL_FRAMEBUFFER_COMPLETE) {
        gd_api_error(GL_INVALID_OPERATION);
        break;
      }
      front_glReadPixels(
          0, 0, w, h, format, type,
          (void *)((uintptr_t)pixels + imageSkip + (uint64_t)i * layer));
    }
    free(compressed);
    if (temporary)
      glDeleteTextures(1, &temporary);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, previous);
    currentRenderer->clientState.framebuffer[2] = previous;
    glDeleteFramebuffers(1, &fb);
  }
done:
  dsa_texture_end(&saved);
}
API(void, glGetCompressedTextureImage,
    (GLuint texture, GLint level, GLsizei bufSize, void *pixels)) {
  DSATexture saved;
  if (!dsa_texture_begin(texture, &saved))
    return;
  GLTexture *t = GLTexture_get(texture);
  GLint w = 0, h = 0, d = 0;
  if (!dsa_image_dimensions(t, saved.target, level, &w, &h, &d))
    goto done;
  GLenum target = saved.target == GL_TEXTURE_CUBE_MAP
                      ? GL_TEXTURE_CUBE_MAP_POSITIVE_X
                      : parseTexTarget(saved.target);
  GDBCLevel *entry = gd_bc_level(t, target, level);
  if (!entry) {
    gd_api_error(GL_INVALID_OPERATION);
    goto done;
  }
  uint64_t slice = getCompressedImageSize(entry->format, w, h, 0),
           need = slice * d;
  if (!dsa_readback_size(bufSize, need, pixels))
    goto done;
  if (t->type == GL_TEXTURE_2D || saved.target == GL_TEXTURE_CUBE_MAP) {
    for (GLint i = 0; i < d; i++)
      front_glGetCompressedTexImage(
          saved.target == GL_TEXTURE_CUBE_MAP
              ? GL_TEXTURE_CUBE_MAP_POSITIVE_X + i
              : saved.target,
          level, (void *)((uintptr_t)pixels + (uint64_t)i * slice));
  } else {
    GLBuffer *pbo = GLBuffer_getBound(GL_PIXEL_PACK_BUFFER);
    if (pbo) {
      if (!gd_bc_read_pbo(entry, pbo->id, (GLintptr)pixels))
        gd_api_error(GL_INVALID_OPERATION);
    } else {
      void *blocks = gd_bc_read(entry);
      if (!blocks && !entry->buffer && !entry->blocks) {
        memset(pixels, 0, need);
        goto done;
      }
      if (!blocks) {
        gd_api_error(GL_OUT_OF_MEMORY);
        goto done;
      }
      memcpy(pixels, blocks, need);
      free(blocks);
    }
  }
done:
  dsa_texture_end(&saved);
}
