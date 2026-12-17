#include "core/Game.h"
#include <SDL3/SDL_main.h>
#include <cstring>

int main(int argc, char** argv) {
    nm::GameOptions options;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--no-audio") == 0) options.audio = false;
        else if (std::strcmp(argv[i], "--save-dir") == 0 && i + 1 < argc) options.saveDir = argv[++i];
        else if (std::strcmp(argv[i], "--assets") == 0 && i + 1 < argc) options.assetDir = argv[++i];
    }
    nm::Game game(options);
    if (!game.init()) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Number Memory", game.error().c_str(), nullptr);
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "%s", game.error().c_str());
        return 1;
    }
    return game.run();
}
