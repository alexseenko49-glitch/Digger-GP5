// gfx/targets.h — small render-target helpers on raw GL (HDR colour + depth textures,
// depth-only shadow maps) and a fullscreen-triangle pass helper.
#pragma once
#include "raylib.h"

namespace gfx {

enum class ColorFmt { None, RGBA8, R8, HDR, HDRA };   // HDR = R11G11B10F / RGBA16F / RGBA8 fallback; HDRA = RGBA16F / RGBA8

struct RT {
    unsigned fbo = 0, color = 0, depth = 0;
    int w = 0, h = 0;
    ColorFmt fmt = ColorFmt::None;
    bool valid() const { return fbo != 0; }
    // raylib view (for BeginTextureMode)
    RenderTexture2D asRenderTexture() const;
};

// Picks the best renderable HDR format once (after the GL context exists). Returns true if a
// float format is used, false if HDR targets fall back to RGBA8 (shaders then encode).
bool hdrInit(bool forceLdr);
bool hdrIsFloat();
const char* hdrFormatName();

RT rtCreate(int w, int h, ColorFmt color, bool depthTex, bool linear = true, bool shadowCompare = false);
void rtDestroy(RT& rt);
void rtBind(const RT& rt);           // binds fbo + viewport (flushes the raylib batch first)
void rtBindScreen();                 // default framebuffer, full render size

// Fullscreen triangle (gl_VertexID based); shader must use the kFullscreenVS vertex shader.
void fsInit();
void fsShutdown();
void fsDraw();                       // draws 3 vertices with the currently bound program
void bindTex(int unit, unsigned tex);
void passBegin(unsigned program);    // disable depth/blend/cull, use program
void passEnd();                      // restore raylib-expected state

void glFinishNow();

}  // namespace gfx
