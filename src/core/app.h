// core/app.h — application shell: command line, window, main loop, screenshot capture.
#pragma once
#include <string>

namespace core {

struct AppOptions {
    std::string screenshot;      // --screenshot out.png : render `frames` frames, save PNG, exit
    std::string scene = "menu";  // --scene menu|city|shelter|apartment|shop|stairwell|inventory|craft
    std::string time = "day";    // --time day|night|dusk
    int frames = 12;             // --frames N
    bool autotest = false;       // --autotest : scripted input run, exit code = failures
    int width = 1280, height = 720;
    bool touch = false;          // --touch : show touch controls on desktop
    unsigned seed = 0;           // --seed N (0 = random/new)
    std::string saveDir;         // --save-dir DIR
    std::string lang;            // --lang ru|uk|en
    bool fixedStep() const { return !screenshot.empty() || autotest; }
};

class AppDelegate {
public:
    virtual ~AppDelegate() = default;
    virtual bool init(const AppOptions& o) = 0;   // called after window/audio/fonts init
    virtual void frame(float dt) = 0;             // update + draw; called between BeginDrawing/EndDrawing
    virtual bool wantsQuit() { return false; }
    virtual int exitCode() { return 0; }
    virtual void shutdown() = 0;
};

AppOptions parseArgs(int argc, char** argv);
int runApp(const AppOptions& opts, AppDelegate& app);

}  // namespace core
