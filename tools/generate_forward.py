#!/usr/bin/env python3
"""Generate type-checked GLES forwards. Input: Khronos OpenGL-Registry/xml/gl.xml."""
from pathlib import Path
import re,sys,xml.etree.ElementTree as ET
root=Path(__file__).resolve().parents[1]
api=ET.parse(sys.argv[1]).getroot()
commands={c.findtext('proto/name'):c for c in api.findall('commands/command') if c.find('proto') is not None}
names='''glGetBooleani_v glFramebufferTexture glBlendEquationi glBlendEquationSeparatei glBlendFunci glBlendFuncSeparatei glColorMaski glEnablei glDisablei glIsEnabledi glMinSampleShading glClearDepthf glDepthRangef glGetShaderPrecisionFormat glReleaseShaderCompiler glBlendColor glBlendFuncSeparate glBlendEquationSeparate glStencilFunc glStencilFuncSeparate glStencilMask glStencilMaskSeparate glStencilOp glStencilOpSeparate glClearStencil glPolygonOffset glSampleCoverage glHint glGetBooleanv glGetIntegeri_v glGetInteger64v glGetInteger64i_v glGetStringi glGetBufferParameteriv glGetBufferParameteri64v glGetBufferPointerv glIsBuffer glMapBufferRange glUnmapBuffer glFlushMappedBufferRange glCopyBufferSubData glBindBufferBase glBindBufferRange glIsVertexArray glGetVertexAttribiv glGetVertexAttribfv glGetVertexAttribPointerv glVertexAttribIPointer glGetVertexAttribIiv glGetVertexAttribIuiv glVertexAttribI4i glVertexAttribI4ui glVertexAttribI4iv glVertexAttribI4uiv glGetAttribLocation glBindAttribLocation glGetActiveAttrib glGetActiveUniform glGetUniformfv glGetUniformiv glGetUniformuiv glGetUniformIndices glGetActiveUniformsiv glGetActiveUniformBlockiv glGetActiveUniformBlockName glGetUniformBlockIndex glUniformBlockBinding glGetAttachedShaders glValidateProgram glIsShader glIsProgram glGenRenderbuffers glDeleteRenderbuffers glIsRenderbuffer glGetRenderbufferParameteriv glFramebufferRenderbuffer glCheckFramebufferStatus glIsFramebuffer glGetFramebufferAttachmentParameteriv glBlitFramebuffer glRenderbufferStorageMultisample glClearBufferfv glClearBufferiv glClearBufferuiv glClearBufferfi glGenSamplers glDeleteSamplers glBindSampler glIsSampler glSamplerParameteri glSamplerParameterf glSamplerParameteriv glSamplerParameterfv glSamplerParameterIiv glSamplerParameterIuiv glGetSamplerParameteriv glGetSamplerParameterfv glFenceSync glDeleteSync glClientWaitSync glWaitSync glIsSync glGetSynciv glGenQueries glDeleteQueries glBeginQuery glEndQuery glGetQueryiv glGetQueryObjectuiv glIsQuery glGenTransformFeedbacks glDeleteTransformFeedbacks glBindTransformFeedback glIsTransformFeedback glBeginTransformFeedback glEndTransformFeedback glPauseTransformFeedback glResumeTransformFeedback glTransformFeedbackVaryings glGetTransformFeedbackVarying glTexStorage2D glTexStorage3D glTexBuffer glTexBufferRange glCopyTexImage2D glCopyTexSubImage2D glCopyTexSubImage3D glCompressedTexImage3D glCompressedTexSubImage3D glTexParameterIiv glTexParameterIuiv glGetTexParameterIiv glGetTexParameterIuiv glGetMultisamplefv glSampleMaski glTexStorage2DMultisample glTexStorage3DMultisample'''.split()
for size in range(1,5):
 for typ in ['f','i','ui']:
  for vector in ['', 'v']:names.append(f'glUniform{size}{typ}{vector}')
for size in ['2','3','4','2x3','3x2','2x4','4x2','3x4','4x3']:names.append(f'glUniformMatrix{size}fv')
existing=set()
for p in (root/'src').glob('*.c'):
 if p.name=='direct_forward.c':continue
 existing.update(re.findall(r'API\([^,]+,\s*(gl\w+)',p.read_text()))
lines=['/* Generated from the Khronos OpenGL registry by tools/generate_forward.py. */','#include "direct_api.h"']
for name in sorted(set(names)-existing):
 c=commands[name];ret=''.join(c.find('proto').itertext()).removesuffix(name).strip()
 params=[ ''.join(p.itertext()).strip() for p in c.findall('param') ];args=[p.findtext('name') for p in c.findall('param')]
 fallback='return;' if ret=='void' else 'return 0;'
 call=f'{name}({",".join(args)});'
 if name.startswith('glClearBuffer'):call='if(GLRenderer_shouldDraw(currentRenderer)) '+call
 lines += [f'API({ret},{name},({",".join(params) or "void"}))'+'{',f'    if(!gd_api_state_change()){{{fallback}}}',f'    {"" if ret=="void" else "return "}{call}','}']
(root/'src/direct_forward.c').write_text('\n'.join(lines)+'\n')
print(f'{len(set(names)-existing)} typed GLES forwards')
