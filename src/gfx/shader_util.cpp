#include "gfx/shader_util.h"
#include "core/log.h"

namespace gfx {

std::string glslPrefix(bool fragment) {
#if defined(DIGGER_ANDROID) || defined(DIGGER_GLES)
    std::string s = "#version 300 es\n";
    s += fragment ? "precision highp float;\nprecision mediump int;\nprecision highp sampler2DShadow;\n" : "precision highp float;\n";
    s += "#define GLES 1\n";
    return s;
#else
    (void)fragment;
    return "#version 330\n";
#endif
}

Shader loadShader(const char* vsBody, const char* fsBody, const char* debugName) {
    std::string vs = glslPrefix(false) + vsBody;
    std::string fs = glslPrefix(true) + fsBody;
    Shader sh = LoadShaderFromMemory(vs.c_str(), fs.c_str());
    if (!IsShaderValid(sh) || sh.id == 0) LOGE("gfx: shader '%s' failed to compile", debugName);
    else LOGI("gfx: shader '%s' ok (id %u)", debugName, sh.id);
    return sh;
}

Shader loadShaderEx(const std::string& vsBody, const std::string& fsBody, const std::string& defines,
                    const std::string& fsCommon, const char* debugName) {
    std::string vs = glslPrefix(false) + defines + vsBody;
    std::string fs = glslPrefix(true) + defines + fsCommon + fsBody;
    Shader sh = LoadShaderFromMemory(vs.c_str(), fs.c_str());
    if (!IsShaderValid(sh) || sh.id == 0) LOGE("gfx: shader '%s' failed to compile", debugName);
    return sh;
}

}  // namespace gfx
