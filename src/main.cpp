// Entry point. On Android raylib's android_main() calls this main().
#include "core/app.h"
#include "game/game.h"

int main(int argc, char** argv) {
    core::AppOptions opts = core::parseArgs(argc, argv);
    game::Game game;
    return core::runApp(opts, game);
}
