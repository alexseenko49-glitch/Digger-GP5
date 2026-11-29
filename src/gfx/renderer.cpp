#include "gfx/renderer.h"
#include "gfx/shader_util.h"
#include "gfx/shaders.h"
#include "gfx/weather.h"
#include "core/log.h"
#include "raymath.h"
#include "rlgl.h"
#include <algorithm>
#include <cmath>

namespace gfx {

Renderer& renderer() {
    static Renderer r;
    return r;
}

static void setV3(Shader s, int loc, Vector3 v) { SetShaderValue(s, loc, &v, SHADER_UNIFORM_VEC3); }
static void setF(Shader s, int loc, float v) { SetShaderValue(s, loc, &v, SHADER_UNIFORM_FLOAT); }
static void setV4(Shader s, int loc, Vector4 v) { SetShaderValue(s, loc, &v, SHADER_UNIFORM_VEC4); }

bool Renderer::init() {
    lit_ = loadShader(shaders::kLitVS, shaders::kLitFS, "lit");
    sky_ = loadShader(shaders::kSkyVS, shaders::kSkyFS, "sky");
    post_ = loadShader(shaders::kPostVS, shaders::kPostFS, "post");
    auto L = [&](const char* n) { return GetShaderLocation(lit_, n); };
    uCamPos_ = L("uCamPos"); uSunDir_ = L("uSunDir"); uSunCol_ = L("uSunCol"); uSkyAmb_ = L("uSkyAmb");
    uGndAmb_ = L("uGndAmb"); uFogCol_ = L("uFogCol"); uFogDen_ = L("uFogDen"); uNumPts_ = L("uNumPts");
    uPtPos_ = L("uPtPos"); uPtCol_ = L("uPtCol"); uSpotPos_ = L("uSpotPos"); uSpotDir_ = L("uSpotDir");
    uSpotCol_ = L("uSpotCol"); uMat_ = L("uMat"); uFlags_ = L("uFlags"); uExposure_ = L("uExposure");
    auto S = [&](const char* n) { return GetShaderLocation(sky_, n); };
    sTop_ = S("uTop"); sHor_ = S("uHorizon"); sSun_ = S("uSunDir"); sSunCol_ = S("uSunCol");
    sNight_ = S("uNight"); sTime_ = S("uTime"); sFog_ = S("uFogCol");
    auto P = [&](const char* n) { return GetShaderLocation(post_, n); };
    pVig_ = P("uVignette"); pSat_ = P("uSaturation"); pCon_ = P("uContrast"); pTime_ = P("uTime"); pGrain_ = P("uGrain");

    rmat_ = LoadMaterialDefault();
    rmat_.shader = lit_;
    skyMesh_ = GenMeshSphere(1.0f, 24, 32);
    weatherInit();
    return lit_.id != 0;
}

void Renderer::shutdown() {
    weatherShutdown();
    if (target_.id) UnloadRenderTexture(target_);
    target_ = {};
    UnloadMesh(skyMesh_);
    rmat_.shader = Shader{rlGetShaderIdDefault(), rlGetShaderLocsDefault()};
    UnloadShader(lit_);
    UnloadShader(sky_);
    UnloadShader(post_);
}

void Renderer::setQuality(int q) { quality_ = std::clamp(q, 0, 2); }

void Renderer::ensureTarget() {
    float scale = quality_ == 0 ? 0.6f : quality_ == 1 ? 0.8f : 1.0f;
    int w = std::max(64, (int)(GetScreenWidth() * scale));
    int h = std::max(64, (int)(GetScreenHeight() * scale));
    if (w == targetW_ && h == targetH_ && target_.id) return;
    if (target_.id) UnloadRenderTexture(target_);
    target_ = LoadRenderTexture(w, h);
    SetTextureFilter(target_.texture, TEXTURE_FILTER_BILINEAR);
    targetW_ = w;
    targetH_ = h;
}

void Renderer::beginScene(const Camera3D& cam, const LightEnv& env, float time) {
    cam_ = cam;
    env_ = env;
    time_ = time;
    stats_ = {};
    opaque_.clear();
    transparent_.clear();
    ensureTarget();
    BeginTextureMode(target_);
    Color fog = {(unsigned char)(env.fogColor.x * 255), (unsigned char)(env.fogColor.y * 255), (unsigned char)(env.fogColor.z * 255), 255};
    ClearBackground(fog);
    BeginMode3D(cam_);
    if (env.drawSky) drawSky();
    applyFrameUniforms();
    inScene_ = true;
}

void Renderer::drawSky() {
    rlDisableDepthMask();
    rlDisableBackfaceCulling();
    setV3(sky_, sTop_, env_.skyTop);
    setV3(sky_, sHor_, env_.skyHorizon);
    setV3(sky_, sSun_, env_.sunDir);
    setV3(sky_, sSunCol_, env_.sunColor);
    setF(sky_, sNight_, env_.night);
    setF(sky_, sTime_, time_);
    setV3(sky_, sFog_, env_.fogColor);
    Material m = LoadMaterialDefault();
    m.shader = sky_;
    Matrix xf = MatrixMultiply(MatrixScale(200, 200, 200), MatrixTranslate(cam_.position.x, cam_.position.y, cam_.position.z));
    DrawMesh(skyMesh_, m, xf);
    RL_FREE(m.maps);
    rlEnableBackfaceCulling();
    rlEnableDepthMask();
}

void Renderer::applyFrameUniforms() {
    setV3(lit_, uCamPos_, cam_.position);
    Vector3 sd = Vector3Normalize(env_.sunDir);
    setV3(lit_, uSunDir_, sd);
    setV3(lit_, uSunCol_, Vector3Scale(env_.sunColor, env_.sunIntensity));
    setV3(lit_, uSkyAmb_, Vector3Scale(env_.skyAmbient, env_.ambientIntensity));
    setV3(lit_, uGndAmb_, Vector3Scale(env_.groundAmbient, env_.ambientIntensity));
    setV3(lit_, uFogCol_, env_.fogColor);
    setF(lit_, uFogDen_, env_.fogDensity);
    setF(lit_, uExposure_, env_.exposure);
    // nearest point lights
    std::vector<const PointLight*> pts;
    for (auto& p : env_.points) pts.push_back(&p);
    Vector3 cp = cam_.position;
    std::sort(pts.begin(), pts.end(), [&](const PointLight* a, const PointLight* b) {
        return Vector3DistanceSqr(a->pos, cp) - a->range * a->range < Vector3DistanceSqr(b->pos, cp) - b->range * b->range;
    });
    int n = std::min((int)pts.size(), kMaxPointLights);
    Vector4 pp[kMaxPointLights]{}, pc[kMaxPointLights]{};
    for (int i = 0; i < n; i++) {
        pp[i] = {pts[i]->pos.x, pts[i]->pos.y, pts[i]->pos.z, pts[i]->range};
        pc[i] = {pts[i]->color.x * pts[i]->intensity, pts[i]->color.y * pts[i]->intensity, pts[i]->color.z * pts[i]->intensity, 0};
    }
    SetShaderValue(lit_, uNumPts_, &n, SHADER_UNIFORM_INT);
    SetShaderValueV(lit_, uPtPos_, pp, SHADER_UNIFORM_VEC4, kMaxPointLights);
    SetShaderValueV(lit_, uPtCol_, pc, SHADER_UNIFORM_VEC4, kMaxPointLights);
    const SpotLight& s = env_.flashlight;
    setV4(lit_, uSpotPos_, {s.pos.x, s.pos.y, s.pos.z, s.on ? s.range : 0.f});
    Vector3 d = Vector3Normalize(s.dir);
    setV4(lit_, uSpotDir_, {d.x, d.y, d.z, s.outerCos});
    setV4(lit_, uSpotCol_, {s.color.x * s.intensity, s.color.y * s.intensity, s.color.z * s.intensity, s.innerCos});
}

void Renderer::draw(const MeshSet& ms, const Matrix& xf, Color tint) {
    for (auto& p : ms.parts) drawPart(p, xf, tint);
}

void Renderer::drawPart(const MeshPart& p, const Matrix& xf, Color tint) {
    const MaterialDesc& md = material(p.mat);
    Item it{&p, xf, tint, 0};
    if (md.transparent || tint.a < 255) {
        Vector3 c = Vector3Transform({0, 0, 0}, xf);
        it.depth = Vector3DistanceSqr(c, cam_.position);
        transparent_.push_back(it);
    } else {
        opaque_.push_back(it);
    }
}

void Renderer::drawItem(const Item& it) {
    const MaterialDesc& md = material(it.part->mat);
    rmat_.maps[MATERIAL_MAP_DIFFUSE].texture = md.albedo.id ? md.albedo : whiteTexture();
    rmat_.maps[MATERIAL_MAP_DIFFUSE].color = it.tint;
    Vector4 mp = {md.specular, md.shininess, md.emissive, md.nightEmissive};
    setV4(lit_, uMat_, mp);
    float flags[2] = {md.unlit ? 1.f : 0.f, env_.night};
    SetShaderValue(lit_, uFlags_, flags, SHADER_UNIFORM_VEC2);
    if (md.doubleSided || md.transparent) rlDisableBackfaceCulling();
    DrawMesh(it.part->mesh, rmat_, it.xf);
    if (md.doubleSided || md.transparent) rlEnableBackfaceCulling();
    stats_.drawCalls++;
    stats_.triangles += it.part->mesh.triangleCount;
}

void Renderer::endScene() {
    if (!inScene_) return;
    // (hook) shadow pass would go here
    for (auto& it : opaque_) drawItem(it);
    std::sort(transparent_.begin(), transparent_.end(), [](const Item& a, const Item& b) { return a.depth > b.depth; });
    rlDisableDepthMask();
    for (auto& it : transparent_) drawItem(it);
    rlEnableDepthMask();
    weatherDraw(cam_, env_, time_);
    EndMode3D();
    EndTextureMode();
    inScene_ = false;
}

void Renderer::renderStandalone(const MeshSet& ms, const Matrix& xf, const Camera3D& cam, const LightEnv& env,
                                RenderTexture2D target, Color clear) {
    Camera3D savedCam = cam_;
    LightEnv savedEnv = env_;
    cam_ = cam;
    env_ = env;
    BeginTextureMode(target);
    ClearBackground(clear);
    BeginMode3D(cam_);
    applyFrameUniforms();
    std::vector<Item> trans;
    for (auto& p : ms.parts) {
        Item it{&p, xf, WHITE, 0};
        if (material(p.mat).transparent) trans.push_back(it); else drawItem(it);
    }
    rlDisableDepthMask();
    for (auto& it : trans) drawItem(it);
    rlEnableDepthMask();
    EndMode3D();
    EndTextureMode();
    cam_ = savedCam;
    env_ = savedEnv;
}

void Renderer::present() {
    BeginShaderMode(post_);
    setF(post_, pVig_, 0.35f + env_.night * 0.25f);
    setF(post_, pSat_, 1.05f - env_.night * 0.2f);
    setF(post_, pCon_, 1.04f);
    setF(post_, pTime_, fmodf(time_, 100.f));
    setF(post_, pGrain_, 0.012f + env_.night * 0.02f);
    Rectangle src = {0, 0, (float)target_.texture.width, -(float)target_.texture.height};
    Rectangle dst = {0, 0, (float)GetScreenWidth(), (float)GetScreenHeight()};
    DrawTexturePro(target_.texture, src, dst, {0, 0}, 0, WHITE);
    EndShaderMode();
}

}  // namespace gfx
