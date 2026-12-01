#include "core/app.h"
#include <cstdio>
#include "core/assets.h"
#include "core/audio.h"
#include "core/i18n.h"
#include "core/input.h"
#include "core/log.h"
#include "core/platform.h"
#include "raylib.h"
#include "rlgl.h"
#include <cstdlib>
#include <cstring>

namespace core {

AppOptions parseArgs(int argc, char** argv) {
    AppOptions o;
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        auto next = [&](const char* def = "") -> std::string { return i + 1 < argc ? argv[++i] : def; };
        if (a == "--screenshot") o.screenshot = next("screenshot.png");
        else if (a == "--scene") o.scene = next("menu");
        else if (a == "--time") o.time = next("day");
        else if (a == "--frames") o.frames = atoi(next("12").c_str());
        else if (a == "--autotest") o.autotest = true;
        else if (a == "--width") o.width = atoi(next("1280").c_str());
        else if (a == "--height") o.height = atoi(next("720").c_str());
        else if (a == "--touch") o.touch = true;
        else if (a == "--seed") o.seed = (unsigned)strtoul(next("0").c_str(), nullptr, 10);
        else if (a == "--save-dir") o.saveDir = next(".");
        else if (a == "--lang") o.lang = next("ru");
        else if (a == "--dump-textures") setenv("DIGGER_DUMP_TEXTURES", next(".").c_str(), 1);   // tex: write every generated map as PNG
        else if (a == "--help" || a == "-h") {
            printf("digger [--screenshot out.png --scene menu|city|shelter|apartment|shop|stairwell|inventory|craft\n"
                   "        --time day|night|dusk --frames N] [--autotest] [--touch] [--seed N]\n"
                   "        [--width W --height H] [--save-dir DIR] [--lang ru|uk|en]\n");
            exit(0);
        }
    }
    if (o.frames < 1) o.frames = 1;
    return o;
}

int runApp(const AppOptions& opts, AppDelegate& app) {
    bool headless = opts.fixedStep();
    if (!kAndroid) {
        unsigned flags = FLAG_WINDOW_RESIZABLE;
        if (!headless) flags |= FLAG_VSYNC_HINT | FLAG_MSAA_4X_HINT;
        SetConfigFlags(flags);
    } else {
        SetConfigFlags(FLAG_FULLSCREEN_MODE);
    }
    SetTraceLogLevel(headless ? LOG_WARNING : LOG_INFO);
    InitWindow(kAndroid ? 0 : opts.width, kAndroid ? 0 : opts.height, "Диггер: ГП-5");
    SetExitKey(KEY_NULL);
    if (!headless) SetTargetFPS(60);
    if (!opts.saveDir.empty()) setSaveDir(opts.saveDir);
    else if (opts.fixedStep() && !kAndroid) setSaveDir(std::string(GetApplicationDirectory()) + (opts.autotest ? "test_save" : "screenshot_save"));
    platformInit();
    if (opts.touch) setTouchUI(true);
    assetsInit();
    if (!headless) audio::init();   // headless runs (xvfb, CI) have no sound device

    if (!app.init(opts)) {
        LOGE("DIGGER: init failed");
        app.shutdown();
        audio::shutdown();
        assetsShutdown();
        CloseWindow();
        return 2;
    }

    int frame = 0;
    int code = 0;
    while (!WindowShouldClose() && !app.wantsQuit()) {
        float dt = headless ? 1.0f / 30.0f : GetFrameTime();
        if (dt > 0.1f) dt = 0.1f;
        input::update();
        audio::update(dt);
        BeginDrawing();
        app.frame(dt);
        frame++;
        if (!opts.screenshot.empty() && frame >= opts.frames) {
            rlDrawRenderBatchActive();
            Image img = LoadImageFromScreen();
            if (img.width != GetScreenWidth() && img.width > 0) ImageResize(&img, GetScreenWidth(), GetScreenHeight());
            bool ok = ExportImage(img, opts.screenshot.c_str());
            UnloadImage(img);
            printf("SCREENSHOT %s %s (%dx%d)\n", ok ? "saved" : "FAILED", opts.screenshot.c_str(), GetScreenWidth(), GetScreenHeight());
            code = ok ? 0 : 1;
            EndDrawing();
            break;
        }
        EndDrawing();
    }
    if (opts.screenshot.empty()) code = app.exitCode();
    app.shutdown();
    audio::shutdown();
    assetsShutdown();
    CloseWindow();
    return code;
}

}  // namespace core
