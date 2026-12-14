#include "gl_api.h"

#define X(type, name) type sky_##name = nullptr;
TAG_GL_FUNCS(X)
#undef X

bool glLoadFunctions(GLProcLoader loader, const char** missingOut){
  if(missingOut) *missingOut = nullptr;
  int missing = 0;
  const char* firstMissing = nullptr;
#define X(type, name) \
  if(!sky_##name){ sky_##name = (type)loader(#name); } \
  if(!sky_##name){ if(!firstMissing) firstMissing = #name; ++missing; }
  TAG_GL_FUNCS(X)
#undef X
  if(missing){ if(missingOut) *missingOut = firstMissing; return false; }
  return true;
}
