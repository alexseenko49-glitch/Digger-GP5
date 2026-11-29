#include "gfx/targets.h"
#include "gfx/gl.h"
#include "core/log.h"
#include "rlgl.h"

namespace gfx {

static GLenum g_hdrIF = GL_RGBA8, g_hdrF = GL_RGBA, g_hdrT = GL_UNSIGNED_BYTE;
static bool g_hdrFloat = false, g_hdraFloat = false;
static const char* g_hdrName = "RGBA8";
static unsigned g_vao = 0;

static bool tryFormat(GLenum ifmt, GLenum fmt, GLenum type) {
    while (glGetError() != GL_NO_ERROR) {}
    GLuint tex = 0, fbo = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, ifmt, 16, 16, 0, fmt, type, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    bool ok = glGetError() == GL_NO_ERROR;
    if (ok) {
        glGenFramebuffers(1, &fbo);
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
        ok = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glDeleteFramebuffers(1, &fbo);
    }
    glBindTexture(GL_TEXTURE_2D, 0);
    glDeleteTextures(1, &tex);
    while (glGetError() != GL_NO_ERROR) {}
    return ok;
}

bool hdrInit(bool forceLdr) {
    rlDrawRenderBatchActive();
    g_hdrFloat = false;
    g_hdrIF = GL_RGBA8; g_hdrF = GL_RGBA; g_hdrT = GL_UNSIGNED_BYTE; g_hdrName = "RGBA8 (encoded)";
    if (!forceLdr) {
        if (tryFormat(GL_R11F_G11F_B10F, GL_RGB, GL_HALF_FLOAT)) {
            g_hdrIF = GL_R11F_G11F_B10F; g_hdrF = GL_RGB; g_hdrT = GL_HALF_FLOAT; g_hdrFloat = true; g_hdrName = "R11G11B10F";
        } else if (tryFormat(GL_RGBA16F, GL_RGBA, GL_HALF_FLOAT)) {
            g_hdrIF = GL_RGBA16F; g_hdrF = GL_RGBA; g_hdrT = GL_HALF_FLOAT; g_hdrFloat = true; g_hdrName = "RGBA16F";
        }
    }
    g_hdraFloat = g_hdrFloat && tryFormat(GL_RGBA16F, GL_RGBA, GL_HALF_FLOAT);
    LOGI("gfx: HDR target format %s", g_hdrName);
    return g_hdrFloat;
}
bool hdrIsFloat() { return g_hdrFloat; }
const char* hdrFormatName() { return g_hdrName; }

RenderTexture2D RT::asRenderTexture() const {
    RenderTexture2D r{};
    r.id = fbo;
    r.texture = Texture2D{color, w, h, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
    r.depth = Texture2D{depth, w, h, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
    return r;
}

RT rtCreate(int w, int h, ColorFmt color, bool depthTex, bool linear, bool shadowCompare) {
    rlDrawRenderBatchActive();
    RT rt;
    rt.w = w; rt.h = h; rt.fmt = color;
    glGenFramebuffers(1, &rt.fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, rt.fbo);
    if (color != ColorFmt::None) {
        GLenum ifmt = GL_RGBA8, fmt = GL_RGBA, type = GL_UNSIGNED_BYTE;
        if (color == ColorFmt::R8) { ifmt = GL_R8; fmt = GL_RED; }
        if (color == ColorFmt::HDR) { ifmt = g_hdrIF; fmt = g_hdrF; type = g_hdrT; }
        if (color == ColorFmt::HDRA && g_hdraFloat) { ifmt = GL_RGBA16F; fmt = GL_RGBA; type = GL_HALF_FLOAT; }
        glGenTextures(1, &rt.color);
        glBindTexture(GL_TEXTURE_2D, rt.color);
        glTexImage2D(GL_TEXTURE_2D, 0, ifmt, w, h, 0, fmt, type, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, linear ? GL_LINEAR : GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, linear ? GL_LINEAR : GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, rt.color, 0);
    } else {
        GLenum none = GL_NONE;
        glDrawBuffers(1, &none);
        glReadBuffer(GL_NONE);
    }
    if (depthTex) {
        glGenTextures(1, &rt.depth);
        glBindTexture(GL_TEXTURE_2D, rt.depth);
        bool small = shadowCompare;
        glTexImage2D(GL_TEXTURE_2D, 0, small ? GL_DEPTH_COMPONENT16 : GL_DEPTH_COMPONENT24, w, h, 0, GL_DEPTH_COMPONENT,
                     small ? GL_UNSIGNED_SHORT : GL_UNSIGNED_INT, nullptr);
        GLenum filt = shadowCompare ? GL_LINEAR : GL_NEAREST;
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filt);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filt);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        if (shadowCompare) {
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
        }
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, rt.depth, 0);
    }
    GLenum st = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    if (st != GL_FRAMEBUFFER_COMPLETE) LOGE("gfx: framebuffer %dx%d incomplete (0x%x)", w, h, (unsigned)st);
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return rt;
}

void rtDestroy(RT& rt) {
    rlDrawRenderBatchActive();
    if (rt.color) glDeleteTextures(1, &rt.color);
    if (rt.depth) glDeleteTextures(1, &rt.depth);
    if (rt.fbo) glDeleteFramebuffers(1, &rt.fbo);
    rt = RT{};
}

void rtBind(const RT& rt) {
    rlDrawRenderBatchActive();
    glBindFramebuffer(GL_FRAMEBUFFER, rt.fbo);
    glViewport(0, 0, rt.w, rt.h);
}

void rtBindScreen() {
    rlDrawRenderBatchActive();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, GetRenderWidth(), GetRenderHeight());
}

void fsInit() {
    if (!g_vao) glGenVertexArrays(1, &g_vao);
}
void fsShutdown() {
    if (g_vao) glDeleteVertexArrays(1, &g_vao);
    g_vao = 0;
}
void fsDraw() {
    glBindVertexArray(g_vao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindVertexArray(0);
}
void bindTex(int unit, unsigned tex) {
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, tex);
}
void passBegin(unsigned program) {
    rlDrawRenderBatchActive();
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDepthMask(GL_FALSE);
    glUseProgram(program);
}
void passEnd() {
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glUseProgram(0);
    glDepthMask(GL_TRUE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_CULL_FACE);
    rlSetBlendMode(RL_BLEND_ALPHA);
}

void glFinishNow() { rlDrawRenderBatchActive(); glFinish(); }

}  // namespace gfx
