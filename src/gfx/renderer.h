// gfx/renderer.h — simple forward renderer.
//
// Frame flow (all inside raylib BeginDrawing/EndDrawing):
//   r.beginScene(camera, env);      // binds the offscreen target, clears, draws the sky
//   r.draw(meshSet, transform);     // queue opaque/transparent parts (any number)
//   r.endScene();                   // flushes opaque, then transparent (back-to-front), weather
//   r.present();                    // post-process to the backbuffer (vignette/grade)
//   ... 2D HUD drawing ...
//
// Extension points for the Graphics agent: shadow pass in endScene() (before flush), extra
// post-processing passes in present(), normal maps (MaterialDesc::normal), more lights.
#pragma once
#include "gfx/lighting.h"
#include "gfx/meshset.h"
#include "raylib.h"
#include <vector>

namespace gfx {

struct RenderStats {
    int drawCalls = 0;
    int triangles = 0;
};

class Renderer {
public:
    bool init();
    void shutdown();

    // 0 = low (0.6x render scale), 1 = medium (0.8x), 2 = high (1.0x)
    void setQuality(int q);
    int quality() const { return quality_; }

    void beginScene(const Camera3D& cam, const LightEnv& env, float time);
    void draw(const MeshSet& ms, const Matrix& xf, Color tint = WHITE);
    void drawPart(const MeshPart& p, const Matrix& xf, Color tint = WHITE);
    void endScene();
    void present();

    const Camera3D& camera() const { return cam_; }
    const LightEnv& env() const { return env_; }
    RenderStats stats() const { return stats_; }

    Shader litShader() const { return lit_; }

    // Renders a mesh set alone into a render texture (inventory icons, previews).
    void renderStandalone(const MeshSet& ms, const Matrix& xf, const Camera3D& cam, const LightEnv& env,
                          RenderTexture2D target, Color clear);

private:
    struct Item { const MeshPart* part; Matrix xf; Color tint; float depth; };
    void ensureTarget();
    void applyFrameUniforms();
    void drawItem(const Item& it);
    void drawSky();

    Shader lit_{}, sky_{}, post_{};
    Material rmat_{};
    Mesh skyMesh_{};
    RenderTexture2D target_{};
    int targetW_ = 0, targetH_ = 0;
    int quality_ = 1;
    Camera3D cam_{};
    LightEnv env_{};
    float time_ = 0;
    std::vector<Item> opaque_, transparent_;
    RenderStats stats_;
    bool inScene_ = false;
    // uniform locations
    int uCamPos_, uSunDir_, uSunCol_, uSkyAmb_, uGndAmb_, uFogCol_, uFogDen_, uNumPts_, uPtPos_, uPtCol_;
    int uSpotPos_, uSpotDir_, uSpotCol_, uMat_, uFlags_, uExposure_;
    int sTop_, sHor_, sSun_, sSunCol_, sNight_, sTime_, sFog_;
    int pVig_, pSat_, pCon_, pTime_, pGrain_;
};

Renderer& renderer();

}  // namespace gfx
