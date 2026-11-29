// gfx/renderer.h — forward PBR renderer with HDR post-processing.
//
// Frame flow (all inside raylib BeginDrawing/EndDrawing):
//   r.beginScene(camera, env, time);   // records camera + lighting, clears the queues
//   r.draw(meshSet, transform);        // queue opaque/transparent parts (any number)
//   r.endScene();                      // shadow maps, env map, main HDR pass (opaque, sky,
//                                      // transparent, particles), volumetrics, bloom
//   r.present();                       // composite (grade + ACES + vignette/grain) + FXAA
//   ... 2D HUD drawing ...
//
// Quality (setQuality): 0 low, 1 medium (default), 2 high. See README.md for what each enables.
// Environment overrides for testing: DIGGER_GFX_QUALITY=0|1|2, DIGGER_GFX_LDR=1 (force the
// RGBA8 fallback), DIGGER_GFX_TIMING=1 (prints CPU+GPU ms per frame, glFinish-synchronised).
#pragma once
#include "gfx/lighting.h"
#include "gfx/meshset.h"
#include "gfx/targets.h"
#include "raylib.h"
#include <string>
#include <unordered_map>
#include <vector>

namespace gfx {

struct RenderStats {
    int drawCalls = 0;
    int triangles = 0;
    int shadowDrawCalls = 0;
    int culled = 0;
};

class Renderer {
public:
    bool init();
    void shutdown();

    // 0 = low, 1 = medium, 2 = high (render scale, shadows, bloom, volumetrics, FXAA, ...)
    void setQuality(int q);
    int quality() const { return quality_; }

    void beginScene(const Camera3D& cam, const LightEnv& env, float time);
    void draw(const MeshSet& ms, const Matrix& xf, Color tint = WHITE);
    void drawPart(const MeshPart& p, const Matrix& xf, Color tint = WHITE);
    // Gas / smoke volume for this frame (between beginScene and endScene); nearest 4 are used.
    void drawFogVolume(const FogVolume& v);
    void endScene();
    void present();

    const Camera3D& camera() const { return cam_; }
    const LightEnv& env() const { return env_; }
    RenderStats stats() const { return stats_; }

    Shader litShader() const { return lit_; }

    // Renders a mesh set alone into a render texture (inventory icons, previews). LDR output.
    void renderStandalone(const MeshSet& ms, const Matrix& xf, const Camera3D& cam, const LightEnv& env,
                          RenderTexture2D target, Color clear);

private:
    struct Item {
        const MeshPart* part;
        Matrix xf;
        Color tint;
        Vector3 c;      // world bounding sphere
        float r;        // < 0 = unknown (never culled)
        float depth;
    };
    struct Settings {
        float scale;
        int shadowSize;
        float shadowDist;
        bool spotShadow;
        int bloomLevels;
        bool volumetrics;
        int volSteps;
        bool fxaa;
    };
    struct Grade {
        Vector3 wb{1, 1, 1}, lift{0, 0, 0}, gain{1, 1, 1};
        float sat = 1, con = 1, vignette = 0.3f, grain = 0.01f, exposure = 1, bloom = 0.06f;
    };
    Settings settings() const;
    void buildShaders();
    void destroyShaders();
    void ensureTargets();
    void destroyTargets();
    void prepareFrame();
    void computeGrade();
    void applyFrameUniforms(bool ldrOutput);
    void bindMaterial(const MaterialDesc& md, Color tint);
    void drawItem(const Item& it);
    void shadowPass();
    void spotShadowPass();
    void envPass();
    void drawSky();
    void volumetricPass();
    void bloomPass();
    int loc(const Shader& s, const char* name);

    // shaders
    Shader lit_{}, depth_{}, sky_{}, envSh_{}, bloomPre_{}, bloomDown_{}, bloomUp_{}, vol_{}, comp_{}, fxaa_{}, part_{};
    int builtQuality_ = -1;
    bool forceLdr_ = false;
    std::unordered_map<std::string, int> locCache_;
    Material rmat_{}, depthMat_{}, skyMat_{};
    Mesh skyMesh_{};
    // targets
    RT scene_, ldr_, volRT_, envRT_, shadow_, spotShadow_, dummyShadow_;
    std::vector<RT> bloom_;
    int targetW_ = 0, targetH_ = 0, targetQ_ = -1;
    bool envMips_ = false;
    int quality_ = 1;
    int qualityOverride_ = -1;
    bool timing_ = false;
    float forceRain_ = -1;   // DIGGER_GFX_RAIN=0..1 (testing)
    int debugView_ = 0;   // DIGGER_GFX_DEBUG: 1 shadow, 2 normals, 3 rough/metal/ao, 4 env specular
    double timeAcc_ = 0;
    int timeFrames_ = 0;
    double frameStart_ = 0;
    // frame state
    Camera3D cam_{};
    LightEnv env_{};      // as given (sRGB colours)
    LightEnv lin_{};      // linearised copy used for shading
    Grade grade_;
    gfx::Grade zoneGrade_ = gfx::Grade::Outdoor;
    float time_ = 0;
    Matrix viewProj_{};
    Vector4 frustum_[6]{};
    bool shadowOn_ = false, spotShadowOn_ = false;
    Matrix shadowVP_{}, spotVP_{};
    float shadowTexel_ = 0, shadowRadius_ = 0, shadowWorldTexel_ = 0, shadowBias_ = 0;
    std::vector<const PointLight*> pts_;
    std::vector<Item> opaque_, transparent_;
    std::vector<FogVolume> fogVols_;
    RenderStats stats_;
    bool inScene_ = false;
    bool sceneReady_ = false;
    bool ldrOut_ = false;
    // cached per-draw uniform locations (lit)
    int uMat_ = -1, uPbr_ = -1, uFlags_ = -1, uMacro_ = -1;
};

Renderer& renderer();

}  // namespace gfx
