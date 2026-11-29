#include "gfx/shaders.h"

namespace gfx::shaders {

// ---------------------------------------------------------------- lit (forward) shader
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
uniform sampler2D texture0;
uniform vec4 colDiffuse;
uniform vec3 uCamPos;
uniform vec3 uSunDir;
uniform vec3 uSunCol;
uniform vec3 uSkyAmb;
uniform vec3 uGndAmb;
uniform vec3 uFogCol;
uniform float uFogDen;
uniform int uNumPts;
uniform vec4 uPtPos[8];   // xyz, range
uniform vec4 uPtCol[8];   // rgb * intensity
uniform vec4 uSpotPos;    // xyz, range (range 0 = off)
uniform vec4 uSpotDir;    // xyz, outer cos
uniform vec4 uSpotCol;    // rgb * intensity, inner cos
uniform vec4 uMat;        // specular, shininess, emissive, nightEmissive
uniform vec2 uFlags;      // unlit, night
uniform float uExposure;
out vec4 finalColor;

vec3 aces(vec3 x) {
    const float a = 2.51; const float b = 0.03; const float c = 2.43; const float d = 0.59; const float e = 0.14;
    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}

void main() {
    vec4 tex = texture(texture0, vUv);
    vec4 base = tex * colDiffuse * vCol;
    if (uMat.w > 0.0) base.a = colDiffuse.a * vCol.a;   // alpha = lit-window mask, not opacity
    if (base.a < 0.04) discard;
    vec3 albedo = base.rgb;
    vec3 N = normalize(vN);
    if (!gl_FrontFacing) N = -N;
    vec3 V = normalize(uCamPos - vPos);
    float dist = length(uCamPos - vPos);
    vec3 col;
    if (uFlags.x > 0.5) {
        col = albedo;
    } else {
        float spec = uMat.x, shin = uMat.y;
        // hemisphere ambient
        vec3 amb = mix(uGndAmb, uSkyAmb, N.y * 0.5 + 0.5);
        vec3 light = amb;
        // sun
        float nd = max(dot(N, uSunDir), 0.0);
        vec3 H = normalize(uSunDir + V);
        vec3 specAcc = uSunCol * pow(max(dot(N, H), 0.0), shin) * spec * step(0.0, nd) * nd;
        light += uSunCol * nd;
        // point lights
        for (int i = 0; i < 8; i++) {
            if (i >= uNumPts) break;
            vec3 Lv = uPtPos[i].xyz - vPos;
            float d = length(Lv);
            float r = uPtPos[i].w;
            if (d > r) continue;
            vec3 L = Lv / max(d, 1e-3);
            float att = 1.0 - d / r; att *= att;
            float ndl = max(dot(N, L), 0.0);
            light += uPtCol[i].rgb * ndl * att;
            specAcc += uPtCol[i].rgb * pow(max(dot(N, normalize(L + V)), 0.0), shin) * spec * att * ndl;
        }
        // flashlight spot
        if (uSpotPos.w > 0.0) {
            vec3 Lv = uSpotPos.xyz - vPos;
            float d = length(Lv);
            vec3 L = Lv / max(d, 1e-3);
            float cd = dot(-L, normalize(uSpotDir.xyz));
            float cone = smoothstep(uSpotDir.w, uSpotCol.w, cd);
            float att = clamp(1.0 - d / uSpotPos.w, 0.0, 1.0);
            att = att * att / (1.0 + 0.08 * d * d) * 3.0;
            float ndl = max(dot(N, L), 0.0);
            light += uSpotCol.rgb * ndl * cone * att;
            specAcc += uSpotCol.rgb * pow(max(dot(N, normalize(L + V)), 0.0), shin) * spec * cone * att * ndl;
        }
        col = albedo * light + specAcc;
        col += albedo * uMat.z;
        col += vec3(1.0, 0.78, 0.48) * albedo * uMat.w * tex.a * uFlags.y * 1.3;   // lit windows at night (mask in alpha)
        col = aces(col * uExposure);
    }
    float alpha = base.a;
    float f = 1.0 - exp(-pow(dist * uFogDen, 2.0));
    col = mix(col, uFogCol, clamp(f, 0.0, 1.0));
    finalColor = vec4(col, alpha);
}
)GLSL";

// ---------------------------------------------------------------- sky dome
const char* kSkyVS = R"GLSL(
in vec3 vertexPosition;
uniform mat4 mvp;
out vec3 vDir;
void main() {
    vDir = vertexPosition;
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}
)GLSL";

const char* kSkyFS = R"GLSL(
in vec3 vDir;
uniform vec3 uTop;
uniform vec3 uHorizon;
uniform vec3 uSunDir;
uniform vec3 uSunCol;
uniform float uNight;
uniform float uTime;
uniform vec3 uFogCol;
out vec4 finalColor;
float hash(vec3 p) { p = fract(p * 0.3183099 + 0.1); p *= 17.0; return fract(p.x * p.y * p.z * (p.x + p.y + p.z)); }
float noise(vec2 p) {
    vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f);
    float a = hash(vec3(i, 1.0)), b = hash(vec3(i + vec2(1, 0), 1.0)), c = hash(vec3(i + vec2(0, 1), 1.0)), d = hash(vec3(i + vec2(1, 1), 1.0));
    return mix(mix(a, b, f.x), mix(c, d, f.x), f.y);
}
void main() {
    vec3 d = normalize(vDir);
    float h = clamp(d.y, -1.0, 1.0);
    vec3 col = mix(uHorizon, uTop, pow(clamp(h, 0.0, 1.0), 0.55));
    col = mix(col, uFogCol * 0.9, clamp(-h * 4.0, 0.0, 1.0));
    // clouds
    if (h > 0.02) {
        vec2 uv = d.xz / (h + 0.15) * 2.0 + vec2(uTime * 0.01, 0.0);
        float c = noise(uv) * 0.6 + noise(uv * 2.3) * 0.3 + noise(uv * 5.1) * 0.1;
        c = smoothstep(0.5, 0.85, c) * smoothstep(0.02, 0.25, h);
        col = mix(col, mix(vec3(1.0), uHorizon * 0.6, uNight), c * 0.55);
    }
    // sun / moon disc
    float sd = max(dot(d, normalize(uSunDir)), 0.0);
    col += uSunCol * (pow(sd, 900.0) * 6.0 + pow(sd, 12.0) * 0.25) * (1.0 - uNight * 0.6);
    // stars
    if (uNight > 0.01 && h > 0.0) {
        vec3 cell = floor(d * 180.0);
        float s = hash(cell);
        float star = step(0.9975, s) * (0.6 + 0.4 * sin(uTime * 3.0 + s * 100.0));
        col += vec3(star) * uNight * smoothstep(0.0, 0.2, h);
    }
    finalColor = vec4(col, 1.0);
}
)GLSL";

// ---------------------------------------------------------------- post-process (fullscreen)
const char* kPostVS = R"GLSL(
in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec4 vertexColor;
uniform mat4 mvp;
out vec2 vUv;
void main() {
    vUv = vertexTexCoord;
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}
)GLSL";

const char* kPostFS = R"GLSL(
in vec2 vUv;
uniform sampler2D texture0;
uniform vec4 colDiffuse;
uniform float uVignette;
uniform float uSaturation;
uniform float uContrast;
uniform float uTime;
uniform float uGrain;
out vec4 finalColor;
void main() {
    vec3 c = texture(texture0, vUv).rgb;
    float l = dot(c, vec3(0.299, 0.587, 0.114));
    c = mix(vec3(l), c, uSaturation);
    c = (c - 0.5) * uContrast + 0.5;
    vec2 q = vUv - 0.5;
    c *= 1.0 - uVignette * dot(q, q) * 2.2;
    float n = fract(sin(dot(vUv * (uTime + 1.0), vec2(12.9898, 78.233))) * 43758.5453);
    c += (n - 0.5) * uGrain;
    finalColor = vec4(clamp(c, 0.0, 1.0), 1.0) * colDiffuse;
}
)GLSL";

}  // namespace gfx::shaders
