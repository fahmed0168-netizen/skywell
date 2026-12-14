#pragma once
// OpenGL 3.3 core entry points, resolved at runtime through a platform loader.
// No GL loader library is linked: Windows uses wglGetProcAddress, Linux uses SDL_GL_GetProcAddress.
#include "glcorearb.h"

typedef void* (*GLProcLoader)(const char*);

#define TAG_GL_FUNCS(X) \
  X(PFNGLGENBUFFERSPROC, glGenBuffers) \
  X(PFNGLBINDBUFFERPROC, glBindBuffer) \
  X(PFNGLBUFFERDATAPROC, glBufferData) \
  X(PFNGLBUFFERSUBDATAPROC, glBufferSubData) \
  X(PFNGLDELETEBUFFERSPROC, glDeleteBuffers) \
  X(PFNGLGENVERTEXARRAYSPROC, glGenVertexArrays) \
  X(PFNGLBINDVERTEXARRAYPROC, glBindVertexArray) \
  X(PFNGLDELETEVERTEXARRAYSPROC, glDeleteVertexArrays) \
  X(PFNGLENABLEVERTEXATTRIBARRAYPROC, glEnableVertexAttribArray) \
  X(PFNGLVERTEXATTRIBPOINTERPROC, glVertexAttribPointer) \
  X(PFNGLCREATESHADERPROC, glCreateShader) \
  X(PFNGLSHADERSOURCEPROC, glShaderSource) \
  X(PFNGLCOMPILESHADERPROC, glCompileShader) \
  X(PFNGLGETSHADERIVPROC, glGetShaderiv) \
  X(PFNGLGETSHADERINFOLOGPROC, glGetShaderInfoLog) \
  X(PFNGLCREATEPROGRAMPROC, glCreateProgram) \
  X(PFNGLATTACHSHADERPROC, glAttachShader) \
  X(PFNGLLINKPROGRAMPROC, glLinkProgram) \
  X(PFNGLGETPROGRAMIVPROC, glGetProgramiv) \
  X(PFNGLGETPROGRAMINFOLOGPROC, glGetProgramInfoLog) \
  X(PFNGLUSEPROGRAMPROC, glUseProgram) \
  X(PFNGLDELETESHADERPROC, glDeleteShader) \
  X(PFNGLDELETEPROGRAMPROC, glDeleteProgram) \
  X(PFNGLGETUNIFORMLOCATIONPROC, glGetUniformLocation) \
  X(PFNGLUNIFORM1IPROC, glUniform1i) \
  X(PFNGLUNIFORM1FPROC, glUniform1f) \
  X(PFNGLUNIFORM2FPROC, glUniform2f) \
  X(PFNGLUNIFORM3FPROC, glUniform3f) \
  X(PFNGLUNIFORM4FPROC, glUniform4f) \
  X(PFNGLUNIFORMMATRIX4FVPROC, glUniformMatrix4fv) \
  X(PFNGLDRAWARRAYSPROC, glDrawArrays) \
  X(PFNGLDRAWELEMENTSPROC, glDrawElements) \
  X(PFNGLVIEWPORTPROC, glViewport) \
  X(PFNGLCLEARPROC, glClear) \
  X(PFNGLCLEARCOLORPROC, glClearColor) \
  X(PFNGLENABLEPROC, glEnable) \
  X(PFNGLDISABLEPROC, glDisable) \
  X(PFNGLBLENDFUNCPROC, glBlendFunc) \
  X(PFNGLDEPTHFUNCPROC, glDepthFunc) \
  X(PFNGLCULLFACEPROC, glCullFace) \
  X(PFNGLGETSTRINGPROC, glGetString) \
  X(PFNGLGETINTEGERVPROC, glGetIntegerv) \
  X(PFNGLREADPIXELSPROC, glReadPixels) \
  X(PFNGLPIXELSTOREIPROC, glPixelStorei) \
  X(PFNGLSCISSORPROC, glScissor) \
  X(PFNGLGENTEXTURESPROC, glGenTextures) \
  X(PFNGLBINDTEXTUREPROC, glBindTexture) \
  X(PFNGLTEXIMAGE2DPROC, glTexImage2D) \
  X(PFNGLTEXPARAMETERIPROC, glTexParameteri) \
  X(PFNGLDELETETEXTURESPROC, glDeleteTextures) \
  X(PFNGLACTIVETEXTUREPROC, glActiveTexture) \
  X(PFNGLGETERRORPROC, glGetError)

#define X(type, name) extern type sky_##name;
TAG_GL_FUNCS(X)
#undef X

#define glGenBuffers sky_glGenBuffers
#define glBindBuffer sky_glBindBuffer
#define glBufferData sky_glBufferData
#define glBufferSubData sky_glBufferSubData
#define glDeleteBuffers sky_glDeleteBuffers
#define glGenVertexArrays sky_glGenVertexArrays
#define glBindVertexArray sky_glBindVertexArray
#define glDeleteVertexArrays sky_glDeleteVertexArrays
#define glEnableVertexAttribArray sky_glEnableVertexAttribArray
#define glVertexAttribPointer sky_glVertexAttribPointer
#define glCreateShader sky_glCreateShader
#define glShaderSource sky_glShaderSource
#define glCompileShader sky_glCompileShader
#define glGetShaderiv sky_glGetShaderiv
#define glGetShaderInfoLog sky_glGetShaderInfoLog
#define glCreateProgram sky_glCreateProgram
#define glAttachShader sky_glAttachShader
#define glLinkProgram sky_glLinkProgram
#define glGetProgramiv sky_glGetProgramiv
#define glGetProgramInfoLog sky_glGetProgramInfoLog
#define glUseProgram sky_glUseProgram
#define glDeleteShader sky_glDeleteShader
#define glDeleteProgram sky_glDeleteProgram
#define glGetUniformLocation sky_glGetUniformLocation
#define glUniform1i sky_glUniform1i
#define glUniform1f sky_glUniform1f
#define glUniform2f sky_glUniform2f
#define glUniform3f sky_glUniform3f
#define glUniform4f sky_glUniform4f
#define glUniformMatrix4fv sky_glUniformMatrix4fv
#define glDrawArrays sky_glDrawArrays
#define glDrawElements sky_glDrawElements
#define glViewport sky_glViewport
#define glClear sky_glClear
#define glClearColor sky_glClearColor
#define glEnable sky_glEnable
#define glDisable sky_glDisable
#define glBlendFunc sky_glBlendFunc
#define glDepthFunc sky_glDepthFunc
#define glCullFace sky_glCullFace
#define glGetString sky_glGetString
#define glGetIntegerv sky_glGetIntegerv
#define glReadPixels sky_glReadPixels
#define glPixelStorei sky_glPixelStorei
#define glScissor sky_glScissor
#define glGenTextures sky_glGenTextures
#define glBindTexture sky_glBindTexture
#define glTexImage2D sky_glTexImage2D
#define glTexParameteri sky_glTexParameteri
#define glDeleteTextures sky_glDeleteTextures
#define glActiveTexture sky_glActiveTexture
#define glGetError sky_glGetError

// Returns false and sets *missingOut to the first name that could not be resolved.
bool glLoadFunctions(GLProcLoader loader, const char** missingOut);
