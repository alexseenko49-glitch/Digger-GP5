#include "gfx/material.h"
#include "gfx/renderer.h"
#include "models/models.h"
#include "tex/texgen.h"
#include "core/assets.h"
#include "core/platform.h"
#include "raylib.h"
#include "raymath.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
int main(int argc, char** argv) {
    std::string model = "car", out = "out.png";
    Vector3 cam = {6, 3, 6}, tgt = {0, 1, 0};
    float night = 0; int frames = 3; float fov = 45;
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        if (a == "--model") model = argv[++i];
        else if (a == "--out") out = argv[++i];
        else if (a == "--cam") sscanf(argv[++i], "%f,%f,%f", &cam.x, &cam.y, &cam.z);
        else if (a == "--target") sscanf(argv[++i], "%f,%f,%f", &tgt.x, &tgt.y, &tgt.z);
        else if (a == "--night") night = 1;
        else if (a == "--fov") fov = atof(argv[++i]);
    }
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(1280, 720, "mviewer");
    core::platformInit(); core::assetsInit();
    gfx::materialsInit();
    tex::buildLibrary();
    if (!gfx::renderer().init()) return 1;
    models::MeshBuilder mb;
    models::showcase(mb, model);
    size_t tris = mb.vertexCount() / 3;
    gfx::MeshSet ms = mb.build();
    printf("MODEL %s triangles %zu parts %zu\n", model.c_str(), tris, ms.parts.size());
    Camera3D c{cam, tgt, {0, 1, 0}, fov, CAMERA_PERSPECTIVE};
    gfx::LightEnv env;
    env.sunDir = Vector3Normalize({0.45f, 0.75f, 0.5f});
    env.fogDensity = 0.002f;
    if (night) { env.night = 1; env.sunIntensity = 0.1f; env.ambientIntensity = 0.25f; env.skyTop = {0.02f,0.03f,0.06f}; env.skyHorizon={0.05f,0.06f,0.1f}; env.fogColor={0.05f,0.06f,0.1f};}
    for (int f = 0; f < frames; f++) {
        BeginDrawing();
        ClearBackground(BLACK);
        gfx::renderer().beginScene(c, env, f / 30.0f);
        gfx::renderer().draw(ms, MatrixIdentity());
        gfx::renderer().endScene();
        gfx::renderer().present();
        EndDrawing();
    }
    Image img = LoadImageFromScreen();
    ExportImage(img, out.c_str());
    printf("saved %s\n", out.c_str());
    CloseWindow();
    return 0;
}
