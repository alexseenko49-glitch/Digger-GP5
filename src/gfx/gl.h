// gfx/gl.h — direct OpenGL access for the renderer's own render targets and passes.
// Desktop GL 3.3 uses raylib's glad loader (already initialised by raylib); Android and the
// desktop GLES check build use the system GLES 3.0 headers.
#pragma once
#if defined(DIGGER_ANDROID) || defined(DIGGER_GLES)
#include <GLES3/gl3.h>
#define DIGGER_GL_ES 1
#else
#include "external/glad.h"
#endif
