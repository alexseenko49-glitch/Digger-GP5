#include "gfx/renderer.h"
#include "gfx/gl.h"
#include "gfx/shader_util.h"
#include "gfx/shaders.h"
#include "gfx/weather.h"
#include "core/log.h"
#include "raymath.h"
#include "rlgl.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace gfx {

Renderer& renderer() {
    static Renderer r;
    return r;
}

static constexpr float kNear = 0.05f, kFar = 900.0f;

static Vector3 lin3(Vector3 c) { return {powf(std::max(c.x, 0.f), 2.2f), powf(std::max(c.y, 0.f), 2.2f), powf(std::max(c.z, 0.f), 2.2f)}; }
static float sat01(float v) { return std::clamp(v, 0.0f, 1.0f); }
static float hashf(float x) { float s = sinf(x * 127.1f) * 43758.5453f; return s - floorf(s); }

int Renderer::loc(const Shader& s, const char* name) {
    std::string key = std::to_string(s.id) + ":" + name;
    auto it = locCache_.find(key);
    if (it != locCache_.end()) return it->second;
    int l = GetShaderLocation(s, name);
    locCache_[key] = l;
    return l;
}

static void setV3(Shader s, int l, Vector3 v) { if (l >= 0) SetShaderValue(s, l, &v, SHADER_UNIFORM_VEC3); }
static void setV2(Shader s, int l, Vector2 v) { if (l >= 0) SetShaderValue(s, l, &v, SHADER_UNIFORM_VEC2); }
static void setF(Shader s, int l, float v) { if (l >= 0) SetShaderValue(s, l, &v, SHADER_UNIFORM_FLOAT); }
static void setI(Shader s, int l, int v) { if (l >= 0) SetShaderValue(s, l, &v, SHADER_UNIFORM_INT); }
static void setV4(Shader s, int l, Vector4 v) { if (l >= 0) SetShaderValue(s, l, &v, SHADER_UNIFORM_VEC4); }
static void setM(Shader s, int l, Matrix m) { if (l >= 0) SetShaderValueMatrix(s, l, m); }

// ------------------------------------------------------------------ settings / quality
Renderer::Settings Renderer::settings() const {
    switch (quality_) {
        case 0: return {0.6f, 1024, 28.0f, false, 4, true, 5, false};
        case 2: return {1.0f, 3072, 55.0f, true, 6, true, 12, true};
        default: return {0.8f, 2048, 40.0f, false, 5, true, 8, true};
    }
}

void Renderer::setQuality(int q) {
    if (qualityOverride_ >= 0) q = qualityOverride_;
    quality_ = std::clamp(q, 0, 2);
    if (lit_.id && builtQuality_ != quality_) buildShaders();
}

// ------------------------------------------------------------------ shaders
void Renderer::destroyShaders() {
    for (Shader* s : {&lit_, &depth_, &sky_, &envSh_, &bloomPre_, &bloomDown_, &bloomUp_, &vol_, &comp_, &fxaa_, &part_})
        if (s->id && s->id != rlGetShaderIdDefault()) UnloadShader(*s);
    lit_ = depth_ = sky_ = envSh_ = bloomPre_ = bloomDown_ = bloomUp_ = vol_ = comp_ = fxaa_ = part_ = Shader{};
    locCache_.clear();
}

void Renderer::buildShaders() {
    rlDrawRenderBatchActive();
    destroyShaders();
    Settings st = settings();
    std::string defs = "#define QUALITY " + std::to_string(quality_) + "\n";
    if (!hdrIsFloat()) defs += "#define HDR_LDR 1\n";
    std::string volDefs = defs + "#define VOL_STEPS " + std::to_string(st.volSteps) + "\n#define FOG_STEPS " +
                          std::to_string(quality_ == 0 ? 6 : quality_ == 1 ? 10 : 16) + "\n";
    if (st.spotShadow) volDefs += "#define VOL_SHADOW 1\n";
    using namespace shaders;
    std::string common = kCommon;
    std::string skyCommon = common + kSkyCommon;
    lit_ = loadShaderEx(kLitVS, kLitFS, defs, common, "lit");
    depth_ = loadShaderEx(kDepthVS, kDepthFS, defs, "", "depth");
    sky_ = loadShaderEx(kSkyVS, kSkyFS, defs, skyCommon, "sky");
    envSh_ = loadShaderEx(kFullscreenVS, kEnvFS, defs, skyCommon, "env");
    bloomPre_ = loadShaderEx(kFullscreenVS, kBloomPreFS, defs, common, "bloomPre");
    bloomDown_ = loadShaderEx(kFullscreenVS, kBloomDownFS, defs, common, "bloomDown");
    bloomUp_ = loadShaderEx(kFullscreenVS, kBloomUpFS, defs, common, "bloomUp");
    vol_ = loadShaderEx(kFullscreenVS, kVolumeFS, volDefs, common, "volume");
    comp_ = loadShaderEx(kFullscreenVS, kCompositeFS, defs, common, "composite");
    fxaa_ = loadShaderEx(kFullscreenVS, kFxaaFS, defs, common, "fxaa");
    part_ = loadShaderEx(kParticleVS, kParticleFS, defs, common, "particle");
    LOGI("gfx: shaders built (quality %d, HDR %s)", quality_, hdrFormatName());
    builtQuality_ = quality_;

    // lit: texture units by raylib material map index (DrawMesh binds map i to unit i)
    lit_.locs[SHADER_LOC_MAP_ALBEDO] = loc(lit_, "texture0");
    lit_.locs[SHADER_LOC_MAP_METALNESS] = loc(lit_, "texOrm");
    lit_.locs[SHADER_LOC_MAP_NORMAL] = loc(lit_, "texNormal");
    lit_.locs[SHADER_LOC_MAP_ROUGHNESS] = loc(lit_, "texShadow");
    lit_.locs[SHADER_LOC_MAP_OCCLUSION] = loc(lit_, "texEnv");
    lit_.locs[SHADER_LOC_MAP_EMISSION] = loc(lit_, "texSpotShadow");
    lit_.locs[SHADER_LOC_MAP_HEIGHT] = loc(lit_, "texMacro");
    const char* names[7] = {"texture0", "texOrm", "texNormal", "texShadow", "texEnv", "texSpotShadow", "texMacro"};
    for (int i = 0; i < 7; i++) setI(lit_, loc(lit_, names[i]), i);
    uMacro_ = loc(lit_, "uMacro");
    uMat_ = loc(lit_, "uMat");
    uPbr_ = loc(lit_, "uPbr");
    uFlags_ = loc(lit_, "uFlags");
    setI(vol_, loc(vol_, "uDepth"), 0);
    setI(vol_, loc(vol_, "uSpotShadow"), 1);
    setI(comp_, loc(comp_, "uScene"), 0);
    setI(comp_, loc(comp_, "uBloom"), 1);
    setI(comp_, loc(comp_, "uVol"), 2);
    for (Shader* s : {&bloomPre_, &bloomDown_, &bloomUp_, &fxaa_}) setI(*s, loc(*s, "uSrc"), 0);
    rmat_.shader = lit_;
    depthMat_.shader = depth_;
    skyMat_.shader = sky_;
    rlDisableShader();
}

bool Renderer::init() {
    const char* q = getenv("DIGGER_GFX_QUALITY");
    if (q && *q) qualityOverride_ = std::clamp(atoi(q), 0, 2);
    if (qualityOverride_ >= 0) quality_ = qualityOverride_;
    const char* l = getenv("DIGGER_GFX_LDR");
    forceLdr_ = l && *l == '1';
    const char* t = getenv("DIGGER_GFX_TIMING");
    timing_ = t && *t == '1';
    const char* rn = getenv("DIGGER_GFX_RAIN");
    if (rn && *rn) forceRain_ = (float)atof(rn);
    const char* dbg = getenv("DIGGER_GFX_DEBUG");
    if (dbg && *dbg) debugView_ = atoi(dbg);
    hdrInit(forceLdr_);
    fsInit();
    rmat_ = LoadMaterialDefault();
    depthMat_ = LoadMaterialDefault();
    skyMat_ = LoadMaterialDefault();
    buildShaders();
    skyMesh_ = GenMeshSphere(1.0f, 16, 24);
    dummyShadow_ = rtCreate(4, 4, ColorFmt::None, true, true, true);
    rtBind(dummyShadow_);
    glClearDepthf(1.0f);
    glClear(GL_DEPTH_BUFFER_BIT);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    weatherInit();
    rlSetClipPlanes(kNear, kFar);
    return lit_.id != 0 && lit_.id != rlGetShaderIdDefault();
}

void Renderer::shutdown() {
    weatherShutdown();
    destroyTargets();
    rtDestroy(dummyShadow_);
    UnloadMesh(skyMesh_);
    for (Material* m : {&rmat_, &depthMat_, &skyMat_}) {
        RL_FREE(m->maps);
        m->maps = nullptr;
    }
    destroyShaders();
    fsShutdown();
}

// ------------------------------------------------------------------ targets
void Renderer::destroyTargets() {
    for (RT* r : {&scene_, &ldr_, &volRT_, &envRT_, &shadow_, &spotShadow_}) rtDestroy(*r);
    for (auto& b : bloom_) rtDestroy(b);
    bloom_.clear();
    targetW_ = targetH_ = 0;
    targetQ_ = -1;
}

void Renderer::ensureTargets() {
    Settings st = settings();
    int w = std::max(64, (int)(GetScreenWidth() * st.scale));
    int h = std::max(64, (int)(GetScreenHeight() * st.scale));
    if (w == targetW_ && h == targetH_ && targetQ_ == quality_ && scene_.valid()) return;
    destroyTargets();
    scene_ = rtCreate(w, h, ColorFmt::HDR, true, true, false);
    if (st.fxaa) ldr_ = rtCreate(w, h, ColorFmt::RGBA8, false, true);
    volRT_ = rtCreate(std::max(16, w / 2), std::max(16, h / 2), ColorFmt::HDRA, false, true);
    envRT_ = rtCreate(128, 64, ColorFmt::HDR, false, true);
    glBindTexture(GL_TEXTURE_2D, envRT_.color);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glBindTexture(GL_TEXTURE_2D, 0);
    envMips_ = false;
    shadow_ = rtCreate(st.shadowSize, st.shadowSize, ColorFmt::None, true, true, true);
    if (st.spotShadow) spotShadow_ = rtCreate(1024, 1024, ColorFmt::None, true, true, true);
    int bw = w / 2, bh = h / 2;
    for (int i = 0; i < st.bloomLevels && bw >= 4 && bh >= 4; i++) {
        bloom_.push_back(rtCreate(bw, bh, ColorFmt::HDR, false, true));
        bw /= 2;
        bh /= 2;
    }
    targetW_ = w;
    targetH_ = h;
    targetQ_ = quality_;
    LOGI("gfx: targets %dx%d (quality %d, shadow %d, bloom %d levels)", w, h, quality_, st.shadowSize, (int)bloom_.size());
}

// ------------------------------------------------------------------ frame setup
void Renderer::beginScene(const Camera3D& cam, const LightEnv& env, float time) {
    if (timing_) {
        glFinishNow();
        frameStart_ = GetTime();
    }
    cam_ = cam;
    env_ = env;
    if (forceRain_ >= 0 && env_.drawSky) env_.rain = forceRain_;
    time_ = time;
    stats_ = {};
    opaque_.clear();
    transparent_.clear();
    fogVols_.clear();
    inScene_ = true;
    sceneReady_ = false;
    prepareFrame();
}

void Renderer::prepareFrame() {
    // zone grade
    zoneGrade_ = env_.grade;
    if (zoneGrade_ == gfx::Grade::Auto) {
        if (env_.drawSky) zoneGrade_ = gfx::Grade::Outdoor;
        else if (env_.fogColor.x + env_.fogColor.y + env_.fogColor.z < 0.05f) zoneGrade_ = gfx::Grade::Shelter;
        else zoneGrade_ = gfx::Grade::Interior;
    }
    // linearised lighting
    lin_ = env_;
    lin_.sunDir = Vector3Normalize(env_.sunDir);
    {   // keep the sun below ~56 deg elevation (50N latitude): longer, more readable shadows
        const float maxY = 0.83f;
        Vector3 d = lin_.sunDir;
        if (d.y > maxY) {
            float hl = sqrtf(d.x * d.x + d.z * d.z);
            Vector3 hz = hl > 1e-3f ? Vector3{d.x / hl, 0, d.z / hl} : Vector3{0, 0, 1};
            float hy = sqrtf(1 - maxY * maxY);
            lin_.sunDir = {hz.x * hy, maxY, hz.z * hy};
        }
    }
    lin_.sunColor = Vector3Scale(lin3(env_.sunColor), env_.sunIntensity * 1.7f);
    float amb = env_.ambientIntensity * 0.8f;
    lin_.skyAmbient = Vector3Scale(lin3(env_.skyAmbient), amb);
    lin_.groundAmbient = Vector3Scale(lin3(env_.groundAmbient), amb);
    lin_.fogColor = Vector3Scale(lin3(env_.fogColor), env_.drawSky ? 1.3f : 1.0f);
    lin_.skyTop = Vector3Scale(lin3(env_.skyTop), 1.3f);   // sky radiance vs. lowered day exposure
    lin_.skyHorizon = Vector3Scale(lin3(env_.skyHorizon), 1.3f);
    if (env_.drawSky && env_.rain > 0.01f) {   // overcast: weaker direct sun, greyer sky, more diffuse light
        float r = sat01(env_.rain);
        lin_.sunColor = Vector3Scale(lin_.sunColor, 1 - 0.72f * r);
        lin_.skyAmbient = Vector3Scale(lin_.skyAmbient, 1 + 0.2f * r);
        auto grey = [&](Vector3 c, float k) { float l = (c.x + c.y + c.z) / 3; return Vector3Lerp(c, {l, l, l * 1.04f}, k); };
        lin_.skyTop = Vector3Scale(grey(lin_.skyTop, 0.7f * r), 1 - 0.3f * r);
        lin_.skyHorizon = grey(lin_.skyHorizon, 0.6f * r);
    }
    if (zoneGrade_ == gfx::Grade::Shelter) {
        // stalker-like murky green haze instead of pure black
        lin_.fogColor = {0.006f, 0.009f, 0.006f};
        lin_.skyAmbient = Vector3Scale(Vector3Multiply(lin_.skyAmbient, {0.85f, 1.0f, 0.8f}), 1.0f);
    }
    // point lights: nearest kMaxPointLights, with shelter lamp flicker
    pts_.clear();
    for (auto& p : env_.points) pts_.push_back(&p);
    Vector3 cp = cam_.position;
    std::sort(pts_.begin(), pts_.end(), [&](const PointLight* a, const PointLight* b) {
        return Vector3DistanceSqr(a->pos, cp) - a->range * a->range < Vector3DistanceSqr(b->pos, cp) - b->range * b->range;
    });
    if ((int)pts_.size() > kMaxPointLights) pts_.resize(kMaxPointLights);
    lin_.points.clear();
    for (const PointLight* p : pts_) {
        PointLight q = *p;
        q.color = lin3(p->color);
        float amt = p->flicker;
        float h = hashf(p->pos.x * 1.31f + p->pos.z * 0.73f + p->pos.y * 0.37f);
        if (amt < 0) amt = (zoneGrade_ == gfx::Grade::Shelter && h < 0.3f) ? 0.85f : 0.0f;
        if (amt > 0) {
            float t = time_;
            float hum = 0.9f + 0.1f * sinf(t * 37.0f + h * 90.0f) * sinf(t * 7.3f + h * 13.0f);
            float slot = floorf(t * 9.0f + h * 50.0f);
            float drop = hashf(slot + h * 100.0f) > 0.86f ? 0.12f : 1.0f;
            float burst = (sinf(t * 0.9f + h * 20.0f) > 0.55f) ? drop : 1.0f;
            q.intensity *= 1.0f - amt * (1.0f - hum * burst);
        }
        q.intensity *= 2.0f;
        lin_.points.push_back(q);
    }
    lin_.flashlight.color = lin3(env_.flashlight.color);
    lin_.flashlight.intensity = env_.flashlight.intensity * 0.45f;
    lin_.spots.clear();
    for (auto& s : env_.spots) {
        if ((int)lin_.spots.size() >= 2) break;
        SpotLight q = s;
        q.color = lin3(s.color);
        lin_.spots.push_back(q);
    }
    computeGrade();

    // camera matrices (same as BeginMode3D on the scene target)
    Settings st = settings();
    int w = std::max(64, (int)(GetScreenWidth() * st.scale));
    int h = std::max(64, (int)(GetScreenHeight() * st.scale));
    float aspect = (float)w / (float)h;
    Matrix view = MatrixLookAt(cam_.position, cam_.target, cam_.up);
    Matrix proj = MatrixPerspective(cam_.fovy * DEG2RAD, aspect, kNear, kFar);
    viewProj_ = MatrixMultiply(view, proj);
    const Matrix& m = viewProj_;
    Vector4 r0 = {m.m0, m.m4, m.m8, m.m12}, r1 = {m.m1, m.m5, m.m9, m.m13}, r2 = {m.m2, m.m6, m.m10, m.m14}, r3 = {m.m3, m.m7, m.m11, m.m15};
    auto add = [](Vector4 a, Vector4 b, float s) { return Vector4{a.x + b.x * s, a.y + b.y * s, a.z + b.z * s, a.w + b.w * s}; };
    frustum_[0] = add(r3, r0, 1); frustum_[1] = add(r3, r0, -1);
    frustum_[2] = add(r3, r1, 1); frustum_[3] = add(r3, r1, -1);
    frustum_[4] = add(r3, r2, 1); frustum_[5] = add(r3, r2, -1);
    for (auto& p : frustum_) {
        float l = sqrtf(p.x * p.x + p.y * p.y + p.z * p.z);
        p = {p.x / l, p.y / l, p.z / l, p.w / l};
    }

    // sun shadow: fitted single cascade around the view frustum slice [0, shadowDist]
    shadowOn_ = zoneGrade_ == gfx::Grade::Outdoor && env_.sunIntensity > 0.03f && lin_.sunDir.y > 0.03f;
    if (shadowOn_) {
        float D = st.shadowDist;
        float tv = tanf(cam_.fovy * DEG2RAD * 0.5f), th = tv * aspect;
        float k2 = tv * tv + th * th;
        float tc = std::min(D, D * (1 + k2) * 0.5f);
        float r = std::max(sqrtf((D - tc) * (D - tc) + D * D * k2), tc);
        r = ceilf(r);
        Vector3 fwd = Vector3Normalize(Vector3Subtract(cam_.target, cam_.position));
        Vector3 center = Vector3Add(cam_.position, Vector3Scale(fwd, tc));
        Vector3 sd = lin_.sunDir;
        Vector3 up = fabsf(sd.y) > 0.99f ? Vector3{0, 0, 1} : Vector3{0, 1, 0};
        float back = 160.0f;
        Matrix lv = MatrixLookAt(Vector3Add(center, Vector3Scale(sd, back)), center, up);
        Matrix lp = MatrixOrtho(-r, r, -r, r, 1.0f, back + r + 40.0f);
        Matrix vp = MatrixMultiply(lv, lp);
        // texel snapping (no shimmering while moving)
        float half = st.shadowSize * 0.5f;
        Vector3 o = Vector3Transform({0, 0, 0}, vp);
        float sx = o.x * half, sy = o.y * half;
        vp = MatrixMultiply(vp, MatrixTranslate((roundf(sx) - sx) / half, (roundf(sy) - sy) / half, 0));
        shadowVP_ = vp;
        shadowRadius_ = D;
        shadowTexel_ = 1.0f / st.shadowSize;
        shadowWorldTexel_ = 2 * r / st.shadowSize;
        shadowBias_ = 0.06f / (back + r + 39.0f);
    }
    spotShadowOn_ = st.spotShadow && env_.flashlight.on && env_.flashlight.shadow && zoneGrade_ != gfx::Grade::Outdoor;
    if (spotShadowOn_) {
        const SpotLight& s = env_.flashlight;
        Vector3 d = Vector3Normalize(s.dir);
        Vector3 up = fabsf(d.y) > 0.99f ? Vector3{0, 0, 1} : Vector3{0, 1, 0};
        float fov = 2 * acosf(std::clamp(s.outerCos, 0.1f, 0.999f)) + 0.15f;
        Matrix lv = MatrixLookAt(s.pos, Vector3Add(s.pos, d), up);
        Matrix lp = MatrixPerspective(fov, 1.0, 0.1, s.range);
        spotVP_ = MatrixMultiply(lv, lp);
    }
}

void Renderer::computeGrade() {
    Grade g;
    float night = sat01(env_.night);
    float exposure = env_.exposure;
    switch (zoneGrade_) {
        case gfx::Grade::Outdoor: {
            float sunUp = sat01(env_.sunDir.y / std::max(0.001f, Vector3Length(env_.sunDir)));
            float low = (1 - sat01((sunUp - 0.05f) / 0.4f)) * (1 - night);   // warm low sun
            Vector3 dayWB = {1.03f, 1.0f, 0.96f}, lowWB = {1.12f, 0.98f, 0.82f}, nightWB = {0.82f, 0.94f, 1.18f};
            g.wb = Vector3Lerp(Vector3Lerp(dayWB, lowWB, low), nightWB, night);
            g.lift = Vector3Lerp({0.0f, 0.004f, 0.012f}, {0.004f, 0.012f, 0.03f}, night);
            g.gain = Vector3Lerp({1.0f, 1.0f, 1.0f}, {0.97f, 1.0f, 1.04f}, night);
            g.sat = 1.0f + low * 0.1f - night * 0.25f;
            g.con = 1.06f + low * 0.04f;
            g.vignette = 0.28f + night * 0.25f;
            g.grain = 0.012f + night * 0.025f;
            g.exposure = exposure * (0.64f + night * 1.3f);
            g.bloom = 0.05f + night * 0.06f + env_.rain * 0.03f;
            break;
        }
        case gfx::Grade::Interior:
            g.wb = {1.06f, 1.0f, 0.9f};
            g.lift = {0.006f, 0.004f, 0.0f};
            g.sat = 1.02f;
            g.con = 1.05f;
            g.vignette = 0.38f;
            g.grain = 0.018f;
            g.exposure = exposure * 1.35f;
            g.bloom = 0.07f;
            break;
        case gfx::Grade::Shelter:
        default:
            g.wb = {0.94f, 1.06f, 0.86f};
            g.lift = {0.006f, 0.016f, 0.008f};
            g.gain = {0.98f, 1.02f, 0.92f};
            g.sat = 0.72f;
            g.con = 1.14f;
            g.vignette = 0.6f;
            g.grain = 0.035f;
            g.exposure = exposure * 1.7f;
            g.bloom = 0.09f;
            break;
    }
    grade_ = g;
}

// ------------------------------------------------------------------ queue
void Renderer::draw(const MeshSet& ms, const Matrix& xf, Color tint) {
    Vector3 c{0, 0, 0};
    float r = -1;
    Vector3 ext = Vector3Subtract(ms.bounds.max, ms.bounds.min);
    if (ext.x > 0 || ext.y > 0 || ext.z > 0) {
        Vector3 lc = Vector3Scale(Vector3Add(ms.bounds.min, ms.bounds.max), 0.5f);
        c = Vector3Transform(lc, xf);
        float sx = Vector3Length({xf.m0, xf.m1, xf.m2}), sy = Vector3Length({xf.m4, xf.m5, xf.m6}), sz = Vector3Length({xf.m8, xf.m9, xf.m10});
        r = Vector3Length(ext) * 0.5f * std::max(sx, std::max(sy, sz)) + 0.05f;
    } else {
        c = Vector3Transform({0, 0, 0}, xf);
    }
    float sx = Vector3Length({xf.m0, xf.m1, xf.m2}), sy = Vector3Length({xf.m4, xf.m5, xf.m6}), sz = Vector3Length({xf.m8, xf.m9, xf.m10});
    float smax = std::max(sx, std::max(sy, sz));
    for (auto& p : ms.parts) {
        const MaterialDesc& md = material(p.mat);
        Vector3 pc = c;
        float pr = r;
        Vector3 pe = Vector3Subtract(p.bounds.max, p.bounds.min);
        if (pe.x > 0 || pe.y > 0 || pe.z > 0) {   // per-part chunk bounds
            pc = Vector3Transform(Vector3Scale(Vector3Add(p.bounds.min, p.bounds.max), 0.5f), xf);
            pr = Vector3Length(pe) * 0.5f * smax + 0.05f;
        }
        Item it{&p, xf, tint, pc, pr, Vector3DistanceSqr(pc, cam_.position)};
        if (md.transparent || tint.a < 255) transparent_.push_back(it);
        else opaque_.push_back(it);
    }
}

void Renderer::drawFogVolume(const FogVolume& v) {
    if (!inScene_) return;
    Vector3 h = Vector3Scale(v.size, 0.5f);
    float r = Vector3Length(h);
    for (auto& p : frustum_)
        if (p.x * v.center.x + p.y * v.center.y + p.z * v.center.z + p.w < -r) return;
    fogVols_.push_back(v);
}

void Renderer::drawPart(const MeshPart& p, const Matrix& xf, Color tint) {
    const MaterialDesc& md = material(p.mat);
    Vector3 c = Vector3Transform({0, 0, 0}, xf);
    Item it{&p, xf, tint, c, -1, Vector3DistanceSqr(c, cam_.position)};
    if (md.transparent || tint.a < 255) transparent_.push_back(it);
    else opaque_.push_back(it);
}

// ------------------------------------------------------------------ uniforms
void Renderer::applyFrameUniforms(bool ldrOutput) {
    Shader s = lit_;
    ldrOut_ = ldrOutput;
    setV3(s, loc(s, "uCamPos"), cam_.position);
    setV3(s, loc(s, "uSunDir"), lin_.sunDir);
    setV3(s, loc(s, "uSunCol"), lin_.sunColor);
    setV3(s, loc(s, "uSkyAmb"), lin_.skyAmbient);
    setV3(s, loc(s, "uGndAmb"), lin_.groundAmbient);
    setV3(s, loc(s, "uFogCol"), lin_.fogColor);
    bool out = zoneGrade_ == gfx::Grade::Outdoor;
    Vector3 fogSun = out ? Vector3Scale(lin_.sunColor, 0.18f * (1 - env_.night)) : Vector3{0, 0, 0};
    setV3(s, loc(s, "uFogSun"), fogSun);
    float hDen = out ? 0.0015f + env_.rain * 0.004f + env_.night * 0.001f : 0.0f;
    setV4(s, loc(s, "uFog"), {env_.fogDensity, hDen, 0.06f, 0.0f});
    // points
    int n = (int)lin_.points.size();
    Vector4 pp[kMaxPointLights]{}, pc[kMaxPointLights]{};
    for (int i = 0; i < n; i++) {
        const PointLight& p = lin_.points[i];
        pp[i] = {p.pos.x, p.pos.y, p.pos.z, p.range};
        pc[i] = {p.color.x * p.intensity, p.color.y * p.intensity, p.color.z * p.intensity, 0};
    }
    setI(s, loc(s, "uNumPts"), n);
    SetShaderValueV(s, loc(s, "uPtPos"), pp, SHADER_UNIFORM_VEC4, kMaxPointLights);
    SetShaderValueV(s, loc(s, "uPtCol"), pc, SHADER_UNIFORM_VEC4, kMaxPointLights);
    // spots: [0] flashlight, then extra spots
    Vector4 sp[3]{}, sdir[3]{}, scol[3]{};
    int ns = 1;
    auto putSpot = [&](int i, const SpotLight& l, bool on) {
        Vector3 d = Vector3Normalize(l.dir);
        sp[i] = {l.pos.x, l.pos.y, l.pos.z, on ? l.range : 0.0f};
        sdir[i] = {d.x, d.y, d.z, l.outerCos};
        scol[i] = {l.color.x * l.intensity, l.color.y * l.intensity, l.color.z * l.intensity, l.innerCos};
    };
    putSpot(0, lin_.flashlight, lin_.flashlight.on);
    for (auto& l : lin_.spots) if (ns < 3) putSpot(ns++, l, true);
    setI(s, loc(s, "uNumSpots"), ns);
    SetShaderValueV(s, loc(s, "uSpotPos"), sp, SHADER_UNIFORM_VEC4, 3);
    SetShaderValueV(s, loc(s, "uSpotDir"), sdir, SHADER_UNIFORM_VEC4, 3);
    SetShaderValueV(s, loc(s, "uSpotCol"), scol, SHADER_UNIFORM_VEC4, 3);
    // environment
    float envI = out ? 1.0f : 1.0f;
    float wet = out ? sat01(env_.rain * 1.4f) : 0.0f;
    setV4(s, loc(s, "uEnv"), {envI, envMips_ ? 6.0f : 0.0f, wet, fmodf(time_, 1000.0f)});
    bool lowLight = zoneGrade_ != gfx::Grade::Outdoor || env_.night > 0.5f;
    float unlitBoost = ldrOutput ? 1.0f : (lowLight ? 3.2f : 1.4f);
    setV4(s, loc(s, "uEmis"), {unlitBoost, 3.0f, grade_.exposure, (float)debugView_});
    // shadows
    bool sh = shadowOn_ && !ldrOutput;
    setM(s, loc(s, "uShadowVP"), shadowVP_);
    setV4(s, loc(s, "uShadowP"), {shadowTexel_, shadowRadius_, shadowWorldTexel_ * 1.2f, sh ? 1.0f : 0.0f});
    setV4(s, loc(s, "uShadowB"), {shadowBias_, 0, 0, 0});
    bool ss = spotShadowOn_ && !ldrOutput;
    setM(s, loc(s, "uSpotVP"), spotVP_);
    setV4(s, loc(s, "uSpotP"), {1.0f / 1024.0f, 0.0004f, 0.04f, ss ? 1.0f : 0.0f});
}

void Renderer::bindMaterial(const MaterialDesc& md, Color tint) {
    rmat_.maps[MATERIAL_MAP_ALBEDO].texture = md.albedo.id ? md.albedo : whiteTexture();
    rmat_.maps[MATERIAL_MAP_ALBEDO].color = tint;
    rmat_.maps[MATERIAL_MAP_METALNESS].texture = md.orm.id ? md.orm : defaultOrmTexture();
    rmat_.maps[MATERIAL_MAP_NORMAL].texture = md.normal.id ? md.normal : flatNormalTexture();
    Texture2D sh{shadowOn_ && !ldrOut_ ? shadow_.depth : dummyShadow_.depth, 1, 1, 1, 0};
    Texture2D ssh{spotShadowOn_ && !ldrOut_ ? spotShadow_.depth : dummyShadow_.depth, 1, 1, 1, 0};
    rmat_.maps[MATERIAL_MAP_ROUGHNESS].texture = sh;
    rmat_.maps[MATERIAL_MAP_OCCLUSION].texture = Texture2D{envRT_.color ? envRT_.color : whiteTexture().id, 1, 1, 1, 0};
    rmat_.maps[MATERIAL_MAP_EMISSION].texture = ssh;
    rmat_.maps[MATERIAL_MAP_HEIGHT].texture = macroTexture();
    float mk = md.macro >= 0 ? md.macro : (md.orm.id ? 1.0f : 0.0f);
    if (md.unlit || md.transparent || ldrOut_) mk = 0;
    setV4(lit_, uMacro_, {mk, 0, 0, 0});
    float f0scale = std::clamp(md.specular / 0.08f, 0.25f, 2.5f);
    Vector4 mp = {md.emissive, md.nightEmissive, md.normal.id ? md.normalScale : 0.0f, md.orm.id ? md.aoStrength : 0.0f};
    setV4(lit_, uMat_, mp);
    setV4(lit_, uPbr_, {materialRoughness(md), md.metallic, md.orm.id ? 1.0f : 0.0f, f0scale});
    Vector4 fl = {md.unlit ? 1.f : 0.f, env_.night, md.wetable ? 1.f : 0.f, ldrOut_ ? 1.f : 0.f};
    setV4(lit_, uFlags_, fl);
}

void Renderer::drawItem(const Item& it) {
    if (it.r > 0) {
        for (auto& p : frustum_) {
            if (p.x * it.c.x + p.y * it.c.y + p.z * it.c.z + p.w < -it.r) {
                stats_.culled++;
                return;
            }
        }
    }
    const MaterialDesc& md = material(it.part->mat);
    bindMaterial(md, it.tint);
    if (md.doubleSided || md.transparent) rlDisableBackfaceCulling();
    DrawMesh(it.part->mesh, rmat_, it.xf);
    if (md.doubleSided || md.transparent) rlEnableBackfaceCulling();
    stats_.drawCalls++;
    stats_.triangles += it.part->mesh.triangleCount;
}

// ------------------------------------------------------------------ passes
static bool sphereInBox(const Matrix& vp, Vector3 c, float r) {
    if (r <= 0) return true;
    Vector3 p = Vector3Transform(c, vp);   // ortho: xy in [-1,1]
    float sx = Vector3Length({vp.m0, vp.m4, vp.m8}), sy = Vector3Length({vp.m1, vp.m5, vp.m9});
    return fabsf(p.x) <= 1 + r * sx && fabsf(p.y) <= 1 + r * sy;
}

void Renderer::shadowPass() {
    rtBind(shadow_);
    glDepthMask(GL_TRUE);
    glClearDepthf(1.0f);
    glClear(GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(1.6f, 3.0f);
    Matrix savedP = rlGetMatrixProjection(), savedV = rlGetMatrixModelview();
    rlSetMatrixProjection(shadowVP_);
    rlSetMatrixModelview(MatrixIdentity());
    for (auto& it : opaque_) {
        const MaterialDesc& md = material(it.part->mat);
        if (!md.castsShadow || md.unlit) continue;
        if (!sphereInBox(shadowVP_, it.c, it.r)) continue;
        DrawMesh(it.part->mesh, depthMat_, it.xf);
        stats_.shadowDrawCalls++;
    }
    rlDrawRenderBatchActive();
    rlSetMatrixProjection(savedP);
    rlSetMatrixModelview(savedV);
    glDisable(GL_POLYGON_OFFSET_FILL);
    glEnable(GL_CULL_FACE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Renderer::spotShadowPass() {
    rtBind(spotShadow_);
    glDepthMask(GL_TRUE);
    glClearDepthf(1.0f);
    glClear(GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(1.5f, 2.0f);
    Matrix savedP = rlGetMatrixProjection(), savedV = rlGetMatrixModelview();
    rlSetMatrixProjection(spotVP_);
    rlSetMatrixModelview(MatrixIdentity());
    Vector3 sp = env_.flashlight.pos;
    float range = env_.flashlight.range;
    for (auto& it : opaque_) {
        const MaterialDesc& md = material(it.part->mat);
        if (!md.castsShadow || md.unlit) continue;
        if (it.r > 0 && Vector3Distance(it.c, sp) > range + it.r) continue;
        DrawMesh(it.part->mesh, depthMat_, it.xf);
        stats_.shadowDrawCalls++;
    }
    rlDrawRenderBatchActive();
    rlSetMatrixProjection(savedP);
    rlSetMatrixModelview(savedV);
    glDisable(GL_POLYGON_OFFSET_FILL);
    glEnable(GL_CULL_FACE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Renderer::envPass() {
    rtBind(envRT_);
    passBegin(envSh_.id);
    Shader s = envSh_;
    setV3(s, loc(s, "uTop"), lin_.skyTop);
    setV3(s, loc(s, "uHorizon"), lin_.skyHorizon);
    setV3(s, loc(s, "uSunDir"), lin_.sunDir);
    setV3(s, loc(s, "uSunCol"), lin_.sunColor);
    setV3(s, loc(s, "uFogCol"), lin_.fogColor);
    setV4(s, loc(s, "uSkyP"), {env_.night, fmodf(time_, 3000.0f), env_.rain, 6.0f});
    bool indoor = zoneGrade_ != gfx::Grade::Outdoor;
    setV4(s, loc(s, "uIndoor"), {indoor ? 1.0f : 0.0f, 0, 0, 0});
    setV3(s, loc(s, "uSkyAmb"), lin_.skyAmbient);
    setV3(s, loc(s, "uGndAmb"), lin_.groundAmbient);
    glUseProgram(envSh_.id);
    fsDraw();
    glBindTexture(GL_TEXTURE_2D, envRT_.color);
    glGenerateMipmap(GL_TEXTURE_2D);
    if (!envMips_) {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        envMips_ = true;
    }
    glBindTexture(GL_TEXTURE_2D, 0);
    passEnd();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Renderer::drawSky() {
    Shader s = sky_;
    setV3(s, loc(s, "uTop"), lin_.skyTop);
    setV3(s, loc(s, "uHorizon"), lin_.skyHorizon);
    setV3(s, loc(s, "uSunDir"), lin_.sunDir);
    setV3(s, loc(s, "uSunCol"), lin_.sunColor);
    setV3(s, loc(s, "uFogCol"), lin_.fogColor);
    setV4(s, loc(s, "uSkyP"), {env_.night, fmodf(time_, 3000.0f), env_.rain, 18.0f});
    setV4(s, loc(s, "uIndoor"), {0, 0, 0, 0});
    rlDisableDepthMask();
    rlDisableBackfaceCulling();
    Matrix xf = MatrixMultiply(MatrixScale(100, 100, 100), MatrixTranslate(cam_.position.x, cam_.position.y, cam_.position.z));
    DrawMesh(skyMesh_, skyMat_, xf);
    rlEnableBackfaceCulling();
    rlEnableDepthMask();
}

void Renderer::endScene() {
    if (!inScene_) return;
    inScene_ = false;
    Settings st = settings();
    ensureTargets();
    rlDrawRenderBatchActive();
    if (shadowOn_) shadowPass();
    if (spotShadowOn_) spotShadowPass();
    envPass();

    // main HDR pass
    BeginTextureMode(scene_.asRenderTexture());
    Vector3 fc = lin_.fogColor;
    if (!hdrIsFloat()) fc = {sqrtf(fc.x / 8), sqrtf(fc.y / 8), sqrtf(fc.z / 8)};
    glClearColor(fc.x, fc.y, fc.z, 1.0f);
    glDepthMask(GL_TRUE);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    BeginMode3D(cam_);
    applyFrameUniforms(false);
    for (auto& it : opaque_) drawItem(it);
    if (env_.drawSky) drawSky();
    std::sort(transparent_.begin(), transparent_.end(), [](const Item& a, const Item& b) { return a.depth > b.depth; });
    rlDisableDepthMask();
    for (auto& it : transparent_) drawItem(it);
    rlEnableDepthMask();
    WeatherCtx wc{cam_, lin_, env_, time_, part_, quality_, zoneGrade_ == gfx::Grade::Outdoor, zoneGrade_ == gfx::Grade::Shelter};
    weatherDraw(wc);
    EndMode3D();
    EndTextureMode();

    if (st.volumetrics) volumetricPass();
    bloomPass();
    sceneReady_ = true;
}

void Renderer::volumetricPass() {
    // density by zone
    float dPts = 0, dSpot = 0;
    switch (zoneGrade_) {
        case gfx::Grade::Outdoor:
            dPts = (0.012f + env_.rain * 0.02f) * sat01(env_.night * 1.5f - 0.3f);
            dSpot = 0.003f + env_.rain * 0.006f;
            break;
        case gfx::Grade::Interior: dPts = 0.004f; dSpot = 0.002f; break;
        default: dPts = 0.025f; dSpot = 0.0035f; break;
    }
    rtBind(volRT_);
    passBegin(vol_.id);
    Shader s = vol_;
    bindTex(0, scene_.depth);
    bindTex(1, spotShadowOn_ ? spotShadow_.depth : dummyShadow_.depth);
    setM(s, loc(s, "uInvVP"), MatrixInvert(viewProj_));
    setV3(s, loc(s, "uCamPos"), cam_.position);
    int n = 0;
    Vector4 pp[kMaxPointLights]{}, pc[kMaxPointLights]{};
    for (auto& p : lin_.points) {
        if (!p.halo || n >= kMaxPointLights) continue;
        pp[n] = {p.pos.x, p.pos.y, p.pos.z, p.range};
        pc[n] = {p.color.x * p.intensity, p.color.y * p.intensity, p.color.z * p.intensity, 1.0f};
        n++;
    }
    setI(s, loc(s, "uNumPts"), n);
    SetShaderValueV(s, loc(s, "uPtPos"), pp, SHADER_UNIFORM_VEC4, kMaxPointLights);
    SetShaderValueV(s, loc(s, "uPtCol"), pc, SHADER_UNIFORM_VEC4, kMaxPointLights);
    const SpotLight& f = lin_.flashlight;
    Vector3 d = Vector3Normalize(f.dir);
    setV4(s, loc(s, "uSpotPos"), {f.pos.x, f.pos.y, f.pos.z, f.on ? f.range : 0.0f});
    setV4(s, loc(s, "uSpotDir"), {d.x, d.y, d.z, f.outerCos});
    setV4(s, loc(s, "uSpotCol"), {f.color.x * f.intensity, f.color.y * f.intensity, f.color.z * f.intensity, f.innerCos});
    setM(s, loc(s, "uSpotVP"), spotVP_);
    setV4(s, loc(s, "uSpotP"), {0, 0.0004f, 0, spotShadowOn_ ? 1.0f : 0.0f});
    setV4(s, loc(s, "uVolP"), {dPts, 60.0f, fmodf(time_ * 13.0f, 1.0f), dSpot});
    // fog volumes (nearest first)
    std::sort(fogVols_.begin(), fogVols_.end(), [&](const FogVolume& a, const FogVolume& b) {
        return Vector3DistanceSqr(a.center, cam_.position) < Vector3DistanceSqr(b.center, cam_.position);
    });
    int nf = std::min((int)fogVols_.size(), kMaxFogVolumes);
    Vector4 fc[kMaxFogVolumes]{}, fh[kMaxFogVolumes]{}, fcol[kMaxFogVolumes]{};
    for (int i = 0; i < nf; i++) {
        const FogVolume& v = fogVols_[i];
        Vector3 c = lin3(v.color);
        fc[i] = {v.center.x, v.center.y, v.center.z, v.density};
        fh[i] = {v.size.x * 0.5f, v.size.y * 0.5f, v.size.z * 0.5f, v.noiseScale};
        fcol[i] = {c.x, c.y, c.z, v.glow};
    }
    setI(s, loc(s, "uNumFog"), nf);
    SetShaderValueV(s, loc(s, "uFogC"), fc, SHADER_UNIFORM_VEC4, kMaxFogVolumes);
    SetShaderValueV(s, loc(s, "uFogH"), fh, SHADER_UNIFORM_VEC4, kMaxFogVolumes);
    SetShaderValueV(s, loc(s, "uFogCol"), fcol, SHADER_UNIFORM_VEC4, kMaxFogVolumes);
    Vector3 amb = Vector3Scale(Vector3Add(lin_.skyAmbient, lin_.groundAmbient), 0.5f);
    setV3(s, loc(s, "uFogAmb"), amb);
    setF(s, loc(s, "uTime"), fmodf(time_, 1000.0f));
    glUseProgram(vol_.id);
    fsDraw();
    passEnd();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Renderer::bloomPass() {
    if (bloom_.empty()) return;
    float scale = hdrIsFloat() ? 1.0f : 0.25f;
    // prefilter: scene -> level 0
    rtBind(bloom_[0]);
    passBegin(bloomPre_.id);
    bindTex(0, scene_.color);
    setV2(bloomPre_, loc(bloomPre_, "uTexel"), {1.0f / scene_.w, 1.0f / scene_.h});
    setV4(bloomPre_, loc(bloomPre_, "uThresh"), {1.0f, 0.6f, scale, 0});
    glUseProgram(bloomPre_.id);
    fsDraw();
    // downsample
    for (size_t i = 1; i < bloom_.size(); i++) {
        rtBind(bloom_[i]);
        glUseProgram(bloomDown_.id);
        bindTex(0, bloom_[i - 1].color);
        setV2(bloomDown_, loc(bloomDown_, "uTexel"), {1.0f / bloom_[i - 1].w, 1.0f / bloom_[i - 1].h});
        glUseProgram(bloomDown_.id);
        fsDraw();
    }
    // upsample + accumulate (additive)
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE);
    for (int i = (int)bloom_.size() - 1; i >= 1; i--) {
        rtBind(bloom_[i - 1]);
        glUseProgram(bloomUp_.id);
        bindTex(0, bloom_[i].color);
        setV2(bloomUp_, loc(bloomUp_, "uTexel"), {0.5f / bloom_[i].w, 0.5f / bloom_[i].h});
        setF(bloomUp_, loc(bloomUp_, "uWeight"), 1.0f);
        glUseProgram(bloomUp_.id);
        fsDraw();
    }
    glDisable(GL_BLEND);
    passEnd();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Renderer::present() {
    if (!sceneReady_) return;
    Settings st = settings();
    bool fx = st.fxaa && ldr_.valid();
    if (fx) rtBind(ldr_);
    else rtBindScreen();
    passBegin(comp_.id);
    Shader s = comp_;
    bindTex(0, scene_.color);
    bindTex(1, bloom_.empty() ? 0 : bloom_[0].color);
    bindTex(2, volRT_.color);
    float scale = hdrIsFloat() ? 1.0f : 0.25f;
    float bloomStrength = bloom_.empty() ? 0.0f : grade_.bloom / std::max(1.0f, (float)bloom_.size() * 0.5f);
    setV4(s, loc(s, "uBloomP"), {bloomStrength, 1.0f / scale, st.volumetrics ? 1.0f : 0.0f, 0});
    setV3(s, loc(s, "uWB"), grade_.wb);
    setV3(s, loc(s, "uLift"), grade_.lift);
    setV3(s, loc(s, "uGain"), grade_.gain);
    setV4(s, loc(s, "uGradeP"), {grade_.sat, grade_.con, grade_.exposure, 0});
    setV4(s, loc(s, "uFx"), {grade_.vignette, grade_.grain, fmodf(time_ * 7.13f, 1.0f), fx ? 1.0f : 0.0f});
    setV2(s, loc(s, "uVolTexel"), {1.0f / std::max(1, volRT_.w), 1.0f / std::max(1, volRT_.h)});
    glUseProgram(comp_.id);
    fsDraw();
    if (fx) {
        rtBindScreen();
        glUseProgram(fxaa_.id);
        bindTex(0, ldr_.color);
        setV2(fxaa_, loc(fxaa_, "uTexel"), {1.0f / ldr_.w, 1.0f / ldr_.h});
        glUseProgram(fxaa_.id);
        fsDraw();
    }
    passEnd();
    rtBindScreen();
    if (timing_) {
        glFinishNow();
        timeAcc_ += GetTime() - frameStart_;
        if (++timeFrames_ >= 10) {
            printf("GFX quality %d %dx%d: %.2f ms/frame (scene+post, glFinish), draws %d (+%d shadow), culled %d, tris %d\n", quality_, targetW_,
                   targetH_, timeAcc_ * 1000.0 / timeFrames_, stats_.drawCalls, stats_.shadowDrawCalls, stats_.culled, stats_.triangles);
            fflush(stdout);
            timeAcc_ = 0;
            timeFrames_ = 0;
        }
    }
}

void Renderer::renderStandalone(const MeshSet& ms, const Matrix& xf, const Camera3D& cam, const LightEnv& env,
                                RenderTexture2D target, Color clear) {
    Camera3D savedCam = cam_;
    LightEnv savedEnv = env_, savedLin = lin_;
    gfx::Grade savedZone = zoneGrade_;
    Grade savedGrade = grade_;
    bool so = shadowOn_, sso = spotShadowOn_;
    float savedTime = time_;
    cam_ = cam;
    env_ = env;
    prepareFrame();
    shadowOn_ = spotShadowOn_ = false;
    grade_.exposure = 1.3f;
    BeginTextureMode(target);
    ClearBackground(clear);
    BeginMode3D(cam_);
    applyFrameUniforms(true);
    std::vector<Item> trans;
    for (auto& p : ms.parts) {
        Item it{&p, xf, WHITE, {0, 0, 0}, -1, 0};
        if (material(p.mat).transparent) trans.push_back(it);
        else drawItem(it);
    }
    rlDisableDepthMask();
    for (auto& it : trans) drawItem(it);
    rlEnableDepthMask();
    EndMode3D();
    EndTextureMode();
    cam_ = savedCam;
    env_ = savedEnv;
    lin_ = savedLin;
    zoneGrade_ = savedZone;
    grade_ = savedGrade;
    shadowOn_ = so;
    spotShadowOn_ = sso;
    time_ = savedTime;
    ldrOut_ = false;
}

}  // namespace gfx
