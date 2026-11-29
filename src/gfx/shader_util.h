// gfx/shader_util.h — GLSL version prefix so one shader source works on GL 3.3 and GLES 3.0.
//
// Write shader bodies in GLSL 330 style (in/out, texture(), user-declared `out vec4 finalColor`)
// without a #version line; loadShader() prepends "#version 330" (desktop) or
// "#version 300 es" + precision qualifiers (Android).
#pragma once
#include "raylib.h"
#include <string>

namespace gfx {

std::string glslPrefix(bool fragment);
Shader loadShader(const char* vsBody, const char* fsBody, const char* debugName);
// `defines` (e.g. "#define QUALITY 2\n") and `common` are inserted after the prefix, before the
// body, in both stages (common only in the fragment stage).
Shader loadShaderEx(const std::string& vsBody, const std::string& fsBody, const std::string& defines,
                    const std::string& fsCommon, const char* debugName);

}  // namespace gfx
