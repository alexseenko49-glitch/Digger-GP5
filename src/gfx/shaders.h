// gfx/shaders.h — embedded GLSL sources (bodies without #version; see shader_util.h).
#pragma once

namespace gfx::shaders {
extern const char* kCommon;       // helpers: HDR encode/decode, noise, ACES, attenuation
extern const char* kLitVS;
extern const char* kLitFS;
extern const char* kDepthVS;
extern const char* kDepthFS;
extern const char* kSkyCommon;    // skyColor(dir) shared by the dome and the env map
extern const char* kSkyVS;
extern const char* kSkyFS;
extern const char* kFullscreenVS;
extern const char* kEnvFS;
extern const char* kBloomPreFS;
extern const char* kBloomDownFS;
extern const char* kBloomUpFS;
extern const char* kVolumeFS;
extern const char* kCompositeFS;
extern const char* kFxaaFS;
extern const char* kParticleVS;
extern const char* kParticleFS;
}  // namespace gfx::shaders
