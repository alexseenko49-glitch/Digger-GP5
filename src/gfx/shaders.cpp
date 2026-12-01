// GLSL sources for the renderer. Bodies only: shader_util prepends #version + precision and the
// renderer prepends per-quality #defines (QUALITY 0/1/2, HDR_LDR when float targets are missing).
// Written in the GLSL 330 / GLSL ES 300 common subset.
#include "gfx/shaders.h"
#include <cstdlib>

namespace gfx::shaders {

// ---------------------------------------------------------------- shared helpers
const char* kCommon = R"GLSL(
#define PI 3.14159265
// HDR target encoding: float targets store linear radiance; the RGBA8 fallback stores
// sqrt(c / 8) so 0..8 fits with acceptable banding.
vec4 encHdr(vec3 c, float a) {
#ifdef HDR_LDR
    return vec4(sqrt(clamp(c * 0.125, 0.0, 1.0)), a);
#else
    return vec4(min(c, vec3(60000.0)), a);
#endif
}
vec3 decHdr(vec3 c) {
#ifdef HDR_LDR
    return c * c * 8.0;
#else
    return c;
#endif
}
float hash12(vec2 p) {
    vec3 p3 = fract(vec3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}
float vnoise(vec2 p) {
    vec2 i = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    float a = hash12(i), b = hash12(i + vec2(1.0, 0.0)), c = hash12(i + vec2(0.0, 1.0)), d = hash12(i + vec2(1.0, 1.0));
    return mix(mix(a, b, f.x), mix(c, d, f.x), f.y);
}
vec2 dirToEquirect(vec3 d) {
    return vec2(atan(d.z, d.x) * (0.5 / PI) + 0.5, clamp(d.y * 0.5 + 0.5, 0.0, 1.0));
}
vec3 acesFilm(vec3 x) {
    const float a = 2.51; const float b = 0.03; const float c = 2.43; const float d = 0.59; const float e = 0.14;
    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}
float spotAtten(float d, float range) {
    float w = clamp(1.0 - d / range, 0.0, 1.0);
    return w * w / (1.0 + 0.08 * d * d) * 3.0;
}
float pointAtten(float d, float range) {
    float x = d / range;
    float w = clamp(1.0 - x * x * x * x, 0.0, 1.0);
    return w * w / (1.0 + 16.0 * x * x);
}
)GLSL";

// ---------------------------------------------------------------- lit (forward PBR) shader
const char* kLitVS = R"GLSL(
in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec3 vertexNormal;
in vec4 vertexColor;
uniform mat4 mvp;
uniform mat4 matModel;
uniform mat4 matNormal;
out vec3 vPos;
out vec2 vUv;
out vec3 vN;
out vec4 vCol;
void main() {
    vPos = (matModel * vec4(vertexPosition, 1.0)).xyz;
    vUv = vertexTexCoord;
    vN = normalize((matNormal * vec4(vertexNormal, 0.0)).xyz);
    vCol = vertexColor;
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}
)GLSL";

const char* kLitFS = R"GLSL(
in vec3 vPos;
in vec2 vUv;
in vec3 vN;
in vec4 vCol;
uniform sampler2D texture0;     // albedo
uniform sampler2D texOrm;       // AO / roughness / metallic
uniform sampler2D texNormal;    // tangent-space normal
uniform sampler2DShadow texShadow;
uniform sampler2D texEnv;       // equirect sky / ambient environment
uniform sampler2DShadow texSpotShadow;
uniform sampler2D texMacro;     // world-space anti-tiling noise
uniform vec4 uMacro;            // strength, -, -, -
uniform vec4 colDiffuse;
uniform vec3 uCamPos;
uniform vec3 uSunDir;
uniform vec3 uSunCol;
uniform vec3 uSkyAmb;
uniform vec3 uGndAmb;
uniform vec3 uFogCol;
uniform vec3 uFogSun;
uniform vec4 uFog;        // exp2 density, height density, height falloff, base height
uniform int uNumPts;
uniform vec4 uPtPos[8];   // xyz, range
uniform vec4 uPtCol[8];   // rgb * intensity
uniform int uNumSpots;
uniform vec4 uSpotPos[3]; // xyz, range  ([0] = flashlight, may be shadowed)
uniform vec4 uSpotDir[3]; // xyz, outer cos
uniform vec4 uSpotCol[3]; // rgb * intensity, inner cos
uniform vec4 uMat;        // emissive, nightEmissive, normalScale, aoStrength
uniform vec4 uPbr;        // roughness, metallic, hasOrm, f0 scale
uniform vec4 uFlags;      // unlit, night, wetable, output mode (0 HDR, 1 LDR tonemapped)
uniform vec4 uEnv;        // env intensity, env max lod, wetness, time
uniform vec4 uEmis;       // unlit boost, window boost, exposure (LDR mode), -
uniform mat4 uShadowVP;
uniform vec4 uShadowP;    // texel, fade radius, normal offset, enabled
uniform vec4 uShadowB;    // depth bias, -, -, -
uniform mat4 uSpotVP;
uniform vec4 uSpotP;      // texel, depth bias, normal offset, enabled
out vec4 finalColor;

float D_GGX(float NoH, float a) {
    float a2 = a * a;
    float f = (NoH * a2 - NoH) * NoH + 1.0;
    return a2 / (PI * f * f + 1e-7);
}
float V_Smith(float NoV, float NoL, float a) {
    return 0.5 / max(mix(2.0 * NoL * NoV, NoL + NoV, a), 1e-4);
}
vec3 F_Schlick(vec3 f0, float VoH) {
    float f = pow(1.0 - VoH, 5.0);
    return f0 + (vec3(1.0) - f0) * f;
}
vec3 envBRDF(vec3 f0, float r, float NoV) {
    const vec4 c0 = vec4(-1.0, -0.0275, -0.572, 0.022);
    const vec4 c1 = vec4(1.0, 0.0425, 1.04, -0.04);
    vec4 rr = r * c0 + c1;
    float a004 = min(rr.x * rr.x, exp2(-9.28 * NoV)) * rr.x + rr.y;
    vec2 AB = vec2(-1.04, 1.04) * a004 + rr.zw;
    return f0 * AB.x + AB.y;
}
// lights are in "Lambert units": diffuse = albedo * E * NoL
vec3 directLight(vec3 N, vec3 V, vec3 L, vec3 E, vec3 diff, vec3 f0, float a, float NoV) {
    float NoL = dot(N, L);
    if (NoL <= 0.0) return vec3(0.0);
    vec3 H = normalize(L + V);
    float NoH = max(dot(N, H), 0.0);
    float VoH = max(dot(V, H), 0.0);
    vec3 F = F_Schlick(f0, VoH);
    vec3 spec = F * min(D_GGX(NoH, a) * V_Smith(NoV, NoL, a) * PI, 64.0);
    return (diff * (vec3(1.0) - F) + spec) * E * NoL;
}
vec3 perturbNormal(vec3 N, vec3 p, vec2 uv, vec3 tn) {
    vec3 dp1 = dFdx(p), dp2 = dFdy(p);
    vec2 duv1 = dFdx(uv), duv2 = dFdy(uv);
    vec3 dp2perp = cross(dp2, N), dp1perp = cross(N, dp1);
    vec3 T = dp2perp * duv1.x + dp1perp * duv2.x;
    vec3 B = dp2perp * duv1.y + dp1perp * duv2.y;
    float m = max(dot(T, T), dot(B, B));
    if (m < 1e-14) return N;
    float inv = inversesqrt(m);
    return normalize(T * (tn.x * inv) + B * (tn.y * inv) + N * tn.z);
}
float sunShadow(vec3 p, vec3 Ng, float dist) {
    if (uShadowP.w < 0.5) return 1.0;
    float ndl = clamp(dot(Ng, uSunDir), 0.0, 1.0);
    vec3 sp = p + Ng * uShadowP.z * (1.5 - ndl);
    vec3 s = (uShadowVP * vec4(sp, 1.0)).xyz * 0.5 + 0.5;
    if (s.x < 0.0 || s.y < 0.0 || s.x > 1.0 || s.y > 1.0 || s.z > 1.0) return 1.0;
    s.z -= uShadowB.x;
    float t = uShadowP.x;
#if QUALITY == 0
    float sh = texture(texShadow, s);
#elif QUALITY == 1
    float sh = 0.25 * (texture(texShadow, s + vec3(-0.5, -0.5, 0.0) * t) + texture(texShadow, s + vec3(0.5, -0.5, 0.0) * t) +
                       texture(texShadow, s + vec3(-0.5, 0.5, 0.0) * t) + texture(texShadow, s + vec3(0.5, 0.5, 0.0) * t));
#else
    float sh = 0.0;
    for (int y = -1; y <= 1; y++)
        for (int x = -1; x <= 1; x++) sh += texture(texShadow, s + vec3(float(x), float(y), 0.0) * t * 1.2);
    sh /= 9.0;
#endif
    float fade = smoothstep(uShadowP.y * 0.8, uShadowP.y, dist);
    return mix(sh, 1.0, fade);
}
float spotShadow(vec3 p, vec3 Ng) {
    if (uSpotP.w < 0.5) return 1.0;
    vec4 lc = uSpotVP * vec4(p + Ng * uSpotP.z, 1.0);
    if (lc.w <= 0.0) return 1.0;
    vec3 s = lc.xyz / lc.w * 0.5 + 0.5;
    if (s.x < 0.0 || s.y < 0.0 || s.x > 1.0 || s.y > 1.0 || s.z > 1.0) return 1.0;
    s.z -= uSpotP.y;
    float t = uSpotP.x;
    return 0.25 * (texture(texSpotShadow, s + vec3(-0.6, -0.6, 0.0) * t) + texture(texSpotShadow, s + vec3(0.6, -0.6, 0.0) * t) +
                   texture(texSpotShadow, s + vec3(-0.6, 0.6, 0.0) * t) + texture(texSpotShadow, s + vec3(0.6, 0.6, 0.0) * t));
}
float fogFactor(float dist, vec3 p) {
    float d = dist * uFog.x;
    if (uFog.y > 0.0) d *= exp(-0.012 * max(0.0, uCamPos.y - uFog.w - 2.0));   // thinner haze for elevated views
    float f = 1.0 - exp(-d * d);
    if (uFog.y > 0.0) {
        float k = uFog.z;
        float dy = p.y - uCamPos.y;
        float line = abs(k * dy) > 1e-3 ? (1.0 - exp(-k * dy)) / (k * dy) : 1.0;
        float fh = uFog.y * exp(-k * (uCamPos.y - uFog.w)) * dist * line;
        f = 1.0 - (1.0 - f) * exp(-max(fh, 0.0));
    }
    return clamp(f, 0.0, 1.0);
}
vec3 envSample(vec3 R, float lod) {
    return decHdr(textureLod(texEnv, dirToEquirect(R), lod).rgb) * uEnv.x;
}

void main() {
    vec4 tex = texture(texture0, vUv);
    vec4 base = tex * colDiffuse * vCol;
    if (uMat.y > 0.0) base.a = colDiffuse.a * vCol.a;   // alpha = lit-window mask, not opacity
    if (base.a < 0.04) discard;
    vec3 albedo = pow(base.rgb, vec3(2.2));
    vec3 Vv = uCamPos - vPos;
    float dist = length(Vv);
    vec3 V = Vv / max(dist, 1e-4);
    vec3 col;
    if (uFlags.x > 0.5) {
        col = albedo * uEmis.x;
    } else {
        vec3 Ng = normalize(vN);
        if (!gl_FrontFacing) Ng = -Ng;
        vec3 N = Ng;
#if QUALITY > 0
        if (uMat.z > 0.0) {
            vec3 tn = texture(texNormal, vUv).xyz * 2.0 - 1.0;
            tn.xy *= uMat.z;
            N = perturbNormal(Ng, vPos, vUv, normalize(tn));
        }
#endif
        vec4 orm = texture(texOrm, vUv);
        float rough = mix(uPbr.x, orm.g, uPbr.z);
        float metal = mix(uPbr.y, orm.b, uPbr.z);
        float ao = mix(1.0, orm.r, uMat.w);
        // anti-tiling: low-frequency world-space variation of albedo / roughness
        if (uMacro.x > 0.0) {
            vec3 an = abs(Ng);
            vec2 wuv = an.y > 0.7 ? vPos.xz : (an.x > an.z ? vPos.zy : vPos.xy);
            vec4 m1 = texture(texMacro, wuv * 0.043);
#if QUALITY > 0
            vec4 m2 = texture(texMacro, wuv * 0.137 + 0.37);
            float v = m1.r * 0.6 + m2.g * 0.4;
#else
            float v = m1.r;
#endif
            float k = uMacro.x;
            albedo *= (1.0 + (v - 0.5) * 0.4 * k) * mix(vec3(1.0), vec3(1.05, 1.0, 0.93), (m1.a - 0.5) * k);
            rough = clamp(rough + (m1.b - 0.5) * 0.16 * k, 0.03, 1.0);
        }
        // rain: wet darkening, glossy film and puddles on flat surfaces
        if (uFlags.z > 0.5 && uEnv.z > 0.0) {
            float up = smoothstep(0.6, 0.95, Ng.y);
            float n = vnoise(vPos.xz * 0.31) * 0.65 + vnoise(vPos.xz * 1.37 + 7.0) * 0.35;
            float wet = uEnv.z * mix(0.45, 1.0, up);
            float puddle = up * smoothstep(0.5, 0.68, n + uEnv.z * 0.22 - 0.12) * uEnv.z;
            albedo *= mix(1.0, 0.5, wet) * mix(1.0, 0.8, puddle);
            rough = mix(rough, 0.22, wet * 0.85);
            rough = mix(rough, 0.03, puddle);
            N = normalize(mix(N, Ng, puddle));
#if QUALITY > 1
            // raindrop ripples in puddles
            vec2 cell = floor(vPos.xz * 3.0);
            vec2 fp = fract(vPos.xz * 3.0) - 0.5;
            float ph = fract(uEnv.w * 1.3 + hash12(cell));
            vec2 ctr = vec2(hash12(cell + 3.1), hash12(cell + 5.7)) - 0.5;
            vec2 dv = fp - ctr * 0.5;
            float r = length(dv);
            float ring = sin((r - ph * 0.5) * 60.0) * smoothstep(0.0, 0.1, ph * 0.5 - r + 0.1) * (1.0 - ph);
            N = normalize(N + vec3(dv.x, 0.0, dv.y) / max(r, 1e-3) * ring * 0.25 * puddle);
#endif
        }
        float a = max(rough * rough, 0.002);
        vec3 f0 = mix(vec3(0.04 * uPbr.w), albedo, metal);
        vec3 diff = albedo * (1.0 - metal);
        float NoV = max(dot(N, V), 1e-3);
        vec3 Lo = vec3(0.0);
        // sun / moon
        if (dot(Ng, uSunDir) > -0.05) {
            float sh = sunShadow(vPos, Ng, dist);
            if (sh > 0.0) Lo += directLight(N, V, uSunDir, uSunCol * sh, diff, f0, a, NoV);
        }
        // point lights
        for (int i = 0; i < 8; i++) {
            if (i >= uNumPts) break;
            vec3 Lv = uPtPos[i].xyz - vPos;
            float d = length(Lv);
            if (d > uPtPos[i].w) continue;
            Lo += directLight(N, V, Lv / max(d, 1e-3), uPtCol[i].rgb * pointAtten(d, uPtPos[i].w), diff, f0, a, NoV);
        }
        // spots (flashlight, headlights)
        for (int i = 0; i < 3; i++) {
            if (i >= uNumSpots) break;
            if (uSpotPos[i].w <= 0.0) continue;
            vec3 Lv = uSpotPos[i].xyz - vPos;
            float d = length(Lv);
            vec3 L = Lv / max(d, 1e-3);
            float cone = smoothstep(uSpotDir[i].w, uSpotCol[i].w, dot(-L, uSpotDir[i].xyz));
            if (cone <= 0.0 || d > uSpotPos[i].w) continue;
            float att = spotAtten(d, uSpotPos[i].w) * cone;
            if (i == 0) att *= spotShadow(vPos, Ng);
            Lo += directLight(N, V, L, uSpotCol[i].rgb * att, diff, f0, a, NoV);
        }
        // ambient: hemisphere irradiance + prefiltered environment specular
        vec3 irr = mix(uGndAmb, uSkyAmb, N.y * 0.5 + 0.5);
        vec3 R = reflect(-V, N);
        vec3 env = envSample(R, rough * uEnv.y);
        float hor = clamp(1.0 + dot(R, Ng), 0.0, 1.0);
        float specOcc = clamp(pow(NoV + ao, exp2(-16.0 * rough - 1.0)) - 1.0 + ao, 0.0, 1.0);
        vec3 spAmb = env * envBRDF(f0, rough, NoV) * hor * hor * specOcc;
        col = diff * irr * ao + spAmb + Lo;
        col += albedo * uMat.x * uEmis.x;
        col += vec3(1.0, 0.62, 0.26) * albedo * uMat.y * tex.a * uFlags.y * uEmis.y;   // lit windows at night
        if (uEmis.w > 0.5) {   // debug views (DIGGER_GFX_DEBUG)
            if (uEmis.w < 1.5) col = vec3(sunShadow(vPos, Ng, dist));
            else if (uEmis.w < 2.5) col = N * 0.5 + 0.5;
            else if (uEmis.w < 3.5) col = vec3(rough, metal, ao);
            else if (uEmis.w < 4.5) col = spAmb * 4.0;
            else if (uEmis.w < 5.5) col = albedo;
            else if (uEmis.w < 6.5) col = vec3(metal);
            else if (uEmis.w < 7.5) col = vec3(ao);
            else col = vec3(orm.rgb);
            finalColor = encHdr(col, 1.0);
            return;
        }
    }
    // fog with sun in-scatter
    float f = fogFactor(dist, vPos);
    vec3 fc = uFogCol + uFogSun * pow(max(dot(-V, uSunDir), 0.0), 6.0);
    col = mix(col, fc, f);
    if (uFlags.w > 0.5) {
        col = pow(acesFilm(col * uEmis.z), vec3(1.0 / 2.2));
        finalColor = vec4(col, base.a);
    } else {
        finalColor = encHdr(col, base.a);
    }
}
)GLSL";

// ---------------------------------------------------------------- depth-only (shadow maps)
const char* kDepthVS = R"GLSL(
in vec3 vertexPosition;
uniform mat4 mvp;
void main() { gl_Position = mvp * vec4(vertexPosition, 1.0); }
)GLSL";
const char* kDepthFS = R"GLSL(
out vec4 finalColor;
void main() { finalColor = vec4(1.0); }
)GLSL";

// ---------------------------------------------------------------- sky (dome + equirect env)
const char* kSkyCommon = R"GLSL(
uniform vec3 uTop;
uniform vec3 uHorizon;
uniform vec3 uSunDir;
uniform vec3 uSunCol;
uniform vec3 uFogCol;
uniform vec4 uSkyP;     // night, time, cloud cover (rain), sun disc intensity
uniform vec4 uIndoor;   // x: 1 = indoor environment (hemisphere only)
uniform vec3 uSkyAmb;
uniform vec3 uGndAmb;
float fbm(vec2 p) {
    float s = 0.0, a = 0.5;
#if QUALITY == 0
    for (int i = 0; i < 3; i++) { s += a * vnoise(p); p = p * 2.03 + vec2(1.7, 9.2); a *= 0.5; }
    return s / 0.875;
#else
    for (int i = 0; i < 5; i++) { s += a * vnoise(p); p = p * 2.03 + vec2(1.7, 9.2); a *= 0.5; }
    return s / 0.96875;
#endif
}
vec3 skyColor(vec3 d, float discScale) {
    if (uIndoor.x > 0.5) {
        return mix(uGndAmb, uSkyAmb, smoothstep(-0.6, 0.6, d.y));
    }
    float night = uSkyP.x, day = 1.0 - night;
    float h = d.y, hp = max(h, 0.0);
    vec3 col = mix(uHorizon, uTop, pow(hp, 0.45));
    col = mix(col, uHorizon * 1.12, exp(-hp * 14.0) * 0.4);
    vec3 S = normalize(uSunDir);
    float mu = dot(d, S);
    float sunLow = 1.0 - smoothstep(0.02, 0.45, S.y);
    // Mie forward scattering around the sun (stronger at sunset)
    float g = 0.78;
    float mie = (1.0 - g * g) / pow(max(1.0 + g * g - 2.0 * g * mu, 1e-3), 1.5) * 0.0796;
    col += uSunCol * mie * (0.06 + 0.3 * sunLow) * day * (1.0 - uSkyP.z * 0.7);
    // warm horizon band on the sun side at dusk
    float side = mu * 0.5 + 0.5;
    col = mix(col, col * vec3(1.55, 0.92, 0.62) + uSunCol * 0.04, sunLow * day * exp(-hp * 5.0) * side * 0.85);
    // below the horizon: ground haze
    col = mix(col, uFogCol, smoothstep(0.0, -0.1, h));
    float cloud = 0.0;
    if (h > 0.0) {
        vec2 uv = d.xz / (h + 0.12) * 0.8 + vec2(uSkyP.y * 0.006, uSkyP.y * 0.002);
        float cov = mix(0.5, 0.26, uSkyP.z);
        float n = fbm(uv);
        float c = smoothstep(cov, cov + 0.32, n);
        float n2 = fbm(uv + S.xz * 0.12);
        float lit = clamp(0.55 + (n - n2) * 3.5, 0.0, 1.0);
        vec3 cDay = mix(uHorizon * 0.62 + vec3(0.05), vec3(1.05, 1.03, 1.0), lit);
        cDay = mix(cDay, cDay * vec3(1.25, 0.78, 0.55) + uSunCol * 0.25 * lit, sunLow * 0.85);
        vec3 cNight = uTop * 1.8 + uHorizon * 0.25 + uSunCol * 0.05 * lit;
        vec3 cc = mix(cDay, cNight, night);
        cc *= mix(1.0, 0.5, uSkyP.z);
        cc += uSunCol * pow(max(mu, 0.0), 10.0) * (1.0 - c) * 0.8 * day;
        cloud = c * smoothstep(0.0, 0.15, h);
        col = mix(col, cc, cloud * 0.96);
    }
    // sun / moon disc
    float disc = smoothstep(0.99955, 0.99975, mu);
    if (night < 0.5) {
        float limb = 1.0 - 0.6 * (1.0 - smoothstep(0.99955, 1.0, mu));
        col += uSunCol * disc * limb * uSkyP.w * discScale * (1.0 - cloud * 0.95);
    } else {
        float mdisc = smoothstep(0.99935, 0.99955, mu);
        vec3 t = d - S * mu;
        float crat = vnoise(t.xz * 900.0) * 0.35 + 0.65;
        col += vec3(0.85, 0.9, 1.0) * mdisc * crat * 2.5 * discScale * (1.0 - cloud * 0.8);
        col += uSunCol * pow(max(mu, 0.0), 120.0) * 0.4 * (1.0 - cloud * 0.5);
    }
    // stars
    if (night > 0.01 && h > 0.0 && discScale > 0.5) {
        vec3 cell = floor(d * 220.0);
        float s = hash12(cell.xy + cell.z * 17.13);
        float tw = 0.6 + 0.4 * sin(uSkyP.y * 3.0 + s * 100.0);
        float star = smoothstep(0.9965, 1.0, s) * tw * 1.6;
        float band = exp(-pow(dot(d, normalize(vec3(0.3, 0.5, 0.8))) * 3.0, 2.0)) * 0.03 * vnoise(d.xz * 30.0);
        col += (vec3(star) + vec3(0.7, 0.75, 1.0) * band) * smoothstep(0.4, 0.85, night) * smoothstep(0.0, 0.25, h) * (1.0 - cloud);
    }
    return max(col, vec3(0.0));
}
)GLSL";

const char* kSkyVS = R"GLSL(
in vec3 vertexPosition;
uniform mat4 mvp;
out vec3 vDir;
void main() {
    vDir = vertexPosition;
    vec4 p = mvp * vec4(vertexPosition, 1.0);
    gl_Position = p.xyww;     // at the far plane: drawn after opaque geometry (early-z)
}
)GLSL";

const char* kSkyFS = R"GLSL(
in vec3 vDir;
out vec4 finalColor;
void main() {
    vec3 d = normalize(vDir);
    vec3 col = skyColor(d, 1.0);
    // tiny dither against banding
    col += (hash12(gl_FragCoord.xy) - 0.5) * 0.004;
    finalColor = encHdr(col, 1.0);
}
)GLSL";

// ---------------------------------------------------------------- fullscreen passes
const char* kFullscreenVS = R"GLSL(
out vec2 vUv;
void main() {
    vec2 p = vec2(float((gl_VertexID << 1) & 2), float(gl_VertexID & 2));
    vUv = p;
    gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);
}
)GLSL";

const char* kEnvFS = R"GLSL(
in vec2 vUv;
out vec4 finalColor;
void main() {
    float y = vUv.y * 2.0 - 1.0;
    float r = sqrt(max(1.0 - y * y, 0.0));
    float phi = (vUv.x - 0.5) * 2.0 * PI;
    vec3 d = vec3(r * cos(phi), y, r * sin(phi));
    vec3 col = skyColor(d, 0.04);
    // ground half: dim reflected ground instead of the haze colour
    if (uIndoor.x < 0.5) col = mix(col, uGndAmb * 0.6, smoothstep(0.0, -0.25, y));
    finalColor = encHdr(col, 1.0);
}
)GLSL";

const char* kBloomPreFS = R"GLSL(
in vec2 vUv;
uniform sampler2D uSrc;
uniform vec2 uTexel;     // source texel
uniform vec4 uThresh;    // threshold, knee, output scale, -
out vec4 finalColor;
vec3 tap(vec2 o) { return decHdr(texture(uSrc, vUv + o * uTexel).rgb); }
float karis(vec3 c) { return 1.0 / (1.0 + max(c.r, max(c.g, c.b))); }
void main() {
    vec3 a = tap(vec2(-1.0, -1.0)), b = tap(vec2(1.0, -1.0)), c = tap(vec2(-1.0, 1.0)), d = tap(vec2(1.0, 1.0));
    float wa = karis(a), wb = karis(b), wc = karis(c), wd = karis(d);
    vec3 col = (a * wa + b * wb + c * wc + d * wd) / (wa + wb + wc + wd);
    float br = max(col.r, max(col.g, col.b));
    float soft = clamp(br - uThresh.x + uThresh.y, 0.0, 2.0 * uThresh.y);
    soft = soft * soft / (4.0 * uThresh.y + 1e-4);
    float contrib = max(soft, br - uThresh.x) / max(br, 1e-4);
    finalColor = vec4(col * contrib * uThresh.z, 1.0);
}
)GLSL";

const char* kBloomDownFS = R"GLSL(
in vec2 vUv;
uniform sampler2D uSrc;
uniform vec2 uTexel;
out vec4 finalColor;
void main() {
    vec2 h = uTexel;
    vec3 s = texture(uSrc, vUv).rgb * 4.0;
    s += texture(uSrc, vUv + vec2(-h.x, -h.y)).rgb;
    s += texture(uSrc, vUv + vec2(h.x, -h.y)).rgb;
    s += texture(uSrc, vUv + vec2(-h.x, h.y)).rgb;
    s += texture(uSrc, vUv + vec2(h.x, h.y)).rgb;
    finalColor = vec4(s / 8.0, 1.0);
}
)GLSL";

const char* kBloomUpFS = R"GLSL(
in vec2 vUv;
uniform sampler2D uSrc;
uniform vec2 uTexel;
uniform float uWeight;
out vec4 finalColor;
void main() {
    vec2 h = uTexel;
    vec3 s = texture(uSrc, vUv + vec2(-2.0 * h.x, 0.0)).rgb + texture(uSrc, vUv + vec2(2.0 * h.x, 0.0)).rgb +
             texture(uSrc, vUv + vec2(0.0, -2.0 * h.y)).rgb + texture(uSrc, vUv + vec2(0.0, 2.0 * h.y)).rgb;
    s += 2.0 * (texture(uSrc, vUv + vec2(-h.x, h.y)).rgb + texture(uSrc, vUv + vec2(h.x, h.y)).rgb +
                texture(uSrc, vUv + vec2(h.x, -h.y)).rgb + texture(uSrc, vUv + vec2(-h.x, -h.y)).rgb);
    finalColor = vec4(s / 12.0 * uWeight, 1.0);
}
)GLSL";

// Volumetric in-scattering (half res): analytic point-light glow + ray-marched flashlight cone
// (with the spot shadow map on high quality).
const char* kVolumeFS = R"GLSL(
in vec2 vUv;
uniform sampler2D uDepth;
uniform sampler2DShadow uSpotShadow;
uniform mat4 uInvVP;
uniform vec3 uCamPos;
uniform int uNumPts;
uniform vec4 uPtPos[8];
uniform vec4 uPtCol[8];   // rgb, halo scale
uniform vec4 uSpotPos;    // xyz, range (0 = off)
uniform vec4 uSpotDir;    // xyz, outer cos
uniform vec4 uSpotCol;    // rgb, inner cos
uniform mat4 uSpotVP;
uniform vec4 uSpotP;      // -, bias, -, shadow enabled
uniform vec4 uVolP;       // density (points), max distance, time, density (spot)
uniform int uNumFog;
uniform vec4 uFogC[4];    // centre, density
uniform vec4 uFogH[4];    // half size, noise scale
uniform vec4 uFogCol[4];  // linear albedo, glow
uniform vec3 uFogAmb;
uniform float uTime;
out vec4 finalColor;
#ifndef FOG_STEPS
#define FOG_STEPS 8
#endif
float hash13(vec3 p) {
    p = fract(p * 0.1031);
    p += dot(p, p.zyx + 31.32);
    return fract((p.x + p.y) * p.z);
}
float noise3(vec3 p) {
    vec3 i = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    float a = mix(mix(hash13(i), hash13(i + vec3(1, 0, 0)), f.x), mix(hash13(i + vec3(0, 1, 0)), hash13(i + vec3(1, 1, 0)), f.x), f.y);
    float b = mix(mix(hash13(i + vec3(0, 0, 1)), hash13(i + vec3(1, 0, 1)), f.x), mix(hash13(i + vec3(0, 1, 1)), hash13(i + vec3(1, 1, 1)), f.x), f.y);
    return mix(a, b, f.z);
}
vec3 lightAtP(vec3 p) {
    vec3 l = uFogAmb;
    for (int i = 0; i < 4; i++) {
        if (i >= uNumPts) break;
        float d = length(uPtPos[i].xyz - p);
        if (d < uPtPos[i].w) l += uPtCol[i].rgb * pointAtten(d, uPtPos[i].w);
    }
    if (uSpotPos.w > 0.0) {
        vec3 lv = p - uSpotPos.xyz;
        float d = length(lv);
        float cone = smoothstep(uSpotDir.w, uSpotCol.w, dot(lv / max(d, 1e-3), uSpotDir.xyz));
        l += uSpotCol.rgb * spotAtten(d, uSpotPos.w) * cone * smoothstep(0.4, 2.5, d) * 0.35;   // weak back-scatter
    }
    return l;
}
#ifndef VOL_STEPS
#define VOL_STEPS 8
#endif
void main() {
    float z = texture(uDepth, vUv).r;
    vec4 wp = uInvVP * vec4(vUv * 2.0 - 1.0, z * 2.0 - 1.0, 1.0);
    wp.xyz /= wp.w;
    vec3 rd = wp.xyz - uCamPos;
    float L = length(rd);
    rd /= max(L, 1e-4);
    L = min(L, uVolP.y);
    vec3 acc = vec3(0.0);
    for (int i = 0; i < 8; i++) {
        if (i >= uNumPts) break;
        vec3 op = uPtPos[i].xyz - uCamPos;
        float b = dot(op, rd);
        float h2 = max(dot(op, op) - b * b, 0.0) + 0.03;
        float h = sqrt(h2);
        float I = (atan((L - b) / h) - atan(-b / h)) / h;
        float w = clamp(1.0 - h / uPtPos[i].w, 0.0, 1.0);
        acc += uPtCol[i].rgb * I * w * w * uPtCol[i].w;
    }
    acc *= uVolP.x;
    if (uSpotPos.w > 0.0) {
        float tEnd = min(L, uSpotPos.w);
        float dt = tEnd / float(VOL_STEPS);
        float jit = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))) + uVolP.z * 7.31);
        vec3 sacc = vec3(0.0);
        for (int k = 0; k < VOL_STEPS; k++) {
            float t = (float(k) + jit) * dt;
            vec3 p = uCamPos + rd * t;
            vec3 lv = p - uSpotPos.xyz;
            float d = length(lv);
            float cone = smoothstep(uSpotDir.w, uSpotCol.w, dot(lv / max(d, 1e-3), uSpotDir.xyz));
            float att = spotAtten(d, uSpotPos.w) * cone;
#ifdef VOL_SHADOW
            if (uSpotP.w > 0.5 && att > 0.0) {
                vec4 lc = uSpotVP * vec4(p, 1.0);
                vec3 s = lc.xyz / lc.w * 0.5 + 0.5;
                if (lc.w > 0.0 && s.x > 0.0 && s.y > 0.0 && s.x < 1.0 && s.y < 1.0) att *= texture(uSpotShadow, vec3(s.xy, s.z - uSpotP.y));
            }
#endif
            sacc += vec3(att);
        }
        acc += uSpotCol.rgb * sacc * dt * uVolP.w;
    }
    // local fog volumes (gas): front-to-back scattering + absorption
    float T = 1.0;
    vec3 scat = vec3(0.0);
    float jit2 = fract(52.9829189 * fract(dot(gl_FragCoord.xy + 17.0, vec2(0.06711056, 0.00583715))) + uVolP.z * 3.17);
    for (int v = 0; v < 4; v++) {
        if (v >= uNumFog) break;
        vec3 c = uFogC[v].xyz, hs = uFogH[v].xyz;
        vec3 inv = 1.0 / (rd + vec3(1e-6));
        vec3 t0 = (c - hs - uCamPos) * inv, t1 = (c + hs - uCamPos) * inv;
        vec3 tmn = min(t0, t1), tmx = max(t0, t1);
        float tn = max(max(max(tmn.x, tmn.y), tmn.z), 0.0);
        float tf = min(min(min(tmx.x, tmx.y), tmx.z), L);
        if (tf <= tn) continue;
        float dt = (tf - tn) / float(FOG_STEPS);
        float ns = uFogH[v].w;
        for (int k = 0; k < FOG_STEPS; k++) {
            vec3 p = uCamPos + rd * (tn + (float(k) + jit2) * dt);
            vec3 q = (p - c) / hs;
            float edge = smoothstep(1.0, 0.55, max(abs(q.x), abs(q.z))) * smoothstep(1.0, 0.6, q.y);
            float hgt = mix(1.4, 0.2, clamp(q.y * 0.5 + 0.5, 0.0, 1.0));
            vec3 w = vec3(uTime * 0.07, uTime * 0.025, uTime * 0.05);
            float n = noise3(p * 0.55 * ns + w) * 0.6 + noise3(p * 1.7 * ns - w * 1.6) * 0.4;
            float dens = uFogC[v].w * edge * hgt * smoothstep(0.2, 0.8, n);
            if (dens <= 0.0) continue;
            vec3 Li = lightAtP(p) + vec3(uFogCol[v].w);
            float a = exp(-dens * dt);
            scat += T * (1.0 - a) * Li * uFogCol[v].rgb;
            T *= a;
        }
    }
    finalColor = vec4(encHdr(acc * T + scat, 1.0).rgb, T);
}
)GLSL";

const char* kCompositeFS = R"GLSL(
in vec2 vUv;
uniform sampler2D uScene;
uniform sampler2D uBloom;
uniform sampler2D uVol;
uniform vec4 uBloomP;    // strength, 1/storage scale, volumetrics on, dirt
uniform vec3 uWB;        // white balance multiplier (linear)
uniform vec3 uLift;      // added to shadows (display space)
uniform vec3 uGain;      // highlight multiplier (display space)
uniform vec4 uGradeP;    // saturation, contrast, exposure, -
uniform vec4 uFx;        // vignette, grain, time, write luma
uniform vec2 uVolTexel;
out vec4 finalColor;
void main() {
    vec3 col = decHdr(texture(uScene, vUv).rgb);
    if (uBloomP.z > 0.5) {
        vec2 t = uVolTexel * 0.75;
        vec4 s0 = texture(uVol, vUv + vec2(-t.x, -t.y)), s1 = texture(uVol, vUv + vec2(t.x, -t.y));
        vec4 s2 = texture(uVol, vUv + vec2(-t.x, t.y)), s3 = texture(uVol, vUv + vec2(t.x, t.y));
        vec3 v = decHdr(s0.rgb) + decHdr(s1.rgb) + decHdr(s2.rgb) + decHdr(s3.rgb);
        float tr = (s0.a + s1.a + s2.a + s3.a) * 0.25;
        col = col * tr + v * 0.25;
    }
    col += texture(uBloom, vUv).rgb * uBloomP.y * uBloomP.x;
    col *= uGradeP.z * uWB;
    col = acesFilm(col);
    col = pow(col, vec3(1.0 / 2.2));
    // lift / gain
    col = col * uGain + uLift * (1.0 - col);
    float l = dot(col, vec3(0.2126, 0.7152, 0.0722));
    col = mix(vec3(l), col, uGradeP.x);
    col = (col - 0.45) * uGradeP.y + 0.45;
    vec2 q = vUv - 0.5;
    col *= 1.0 - uFx.x * pow(dot(q, q) * 2.0, 1.4);
    float n = hash12(vUv * 1931.7 + fract(uFx.z) * 117.0) - 0.5;
    col += n * (uFx.y * (1.0 - l * 0.7) + 1.0 / 255.0);
    col = clamp(col, 0.0, 1.0);
    finalColor = vec4(col, uFx.w > 0.5 ? dot(col, vec3(0.299, 0.587, 0.114)) : 1.0);
}
)GLSL";

const char* kFxaaFS = R"GLSL(
in vec2 vUv;
uniform sampler2D uSrc;
uniform vec2 uTexel;
out vec4 finalColor;
void main() {
    vec4 cM = texture(uSrc, vUv);
    float lM = cM.a;
    float lNW = texture(uSrc, vUv + vec2(-1.0, -1.0) * uTexel).a;
    float lNE = texture(uSrc, vUv + vec2(1.0, -1.0) * uTexel).a;
    float lSW = texture(uSrc, vUv + vec2(-1.0, 1.0) * uTexel).a;
    float lSE = texture(uSrc, vUv + vec2(1.0, 1.0) * uTexel).a;
    float lMin = min(lM, min(min(lNW, lNE), min(lSW, lSE)));
    float lMax = max(lM, max(max(lNW, lNE), max(lSW, lSE)));
    if (lMax - lMin < max(0.0312, lMax * 0.125)) { finalColor = vec4(cM.rgb, 1.0); return; }
    vec2 dir = vec2(-((lNW + lNE) - (lSW + lSE)), ((lNW + lSW) - (lNE + lSE)));
    float dirReduce = max((lNW + lNE + lSW + lSE) * (0.25 * 0.125), 1.0 / 128.0);
    float rcpDirMin = 1.0 / (min(abs(dir.x), abs(dir.y)) + dirReduce);
    dir = clamp(dir * rcpDirMin, vec2(-8.0), vec2(8.0)) * uTexel;
    vec3 rgbA = 0.5 * (texture(uSrc, vUv + dir * (1.0 / 3.0 - 0.5)).rgb + texture(uSrc, vUv + dir * (2.0 / 3.0 - 0.5)).rgb);
    vec3 rgbB = rgbA * 0.5 + 0.25 * (texture(uSrc, vUv + dir * -0.5).rgb + texture(uSrc, vUv + dir * 0.5).rgb);
    float lB = dot(rgbB, vec3(0.299, 0.587, 0.114));
    finalColor = vec4((lB < lMin || lB > lMax) ? rgbA : rgbB, 1.0);
}
)GLSL";

// ---------------------------------------------------------------- particles (rlgl batch)
const char* kParticleVS = R"GLSL(
in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec4 vertexColor;
uniform mat4 mvp;
out vec2 vUv;
out vec4 vCol;
out vec3 vPos;
void main() {
    vUv = vertexTexCoord;
    vCol = vertexColor;
    vPos = vertexPosition;
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}
)GLSL";

const char* kParticleFS = R"GLSL(
in vec2 vUv;
in vec4 vCol;
in vec3 vPos;
uniform sampler2D texture0;
uniform vec4 colDiffuse;
uniform vec3 uCamPos;
uniform vec4 uPart;      // intensity, fog density, -, -
out vec4 finalColor;
void main() {
    vec4 t = texture(texture0, vUv) * vCol * colDiffuse;
    float d = length(vPos - uCamPos) * uPart.y;
    float fog = exp(-d * d);
    vec3 c = pow(t.rgb, vec3(2.2)) * uPart.x;
    finalColor = encHdr(c, t.a * fog);
}
)GLSL";

}  // namespace gfx::shaders
