#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "desktop/editor.hpp"
#include "game/level.hpp"
#include <charconv>
#include <cstdio>
#include <cstring>

using namespace cow;
static int error() {
    std::fprintf(stderr, "Cow Attack: %s\n", SDL_GetError());
    return 1;
}
template <int Colours> static int start(SDL_Renderer *renderer, bool smoke, int startLevel) {
    Game game(SDL_GetTicksNS());
    if (startLevel != 1) {
        game.level = startLevel - 1;
        game.load();
    }
    const int from = game.player.x;
    SDL_HideCursor();
    switch (play<Colours>(renderer, game, smoke)) {
    case Ending::Error:
        return error();
    case Ending::Tested:
        return game.level + 1 == startLevel && game.player.x > from ? 0 : 1;
    default:
        return 0;
    }
}
// Parse the number after argv[i] and step past it. Reject trailing characters.
static bool number(int argc, char **argv, int &i, int &out) {
    const char *value = ++i < argc ? argv[i] : "";
    const char *end = value + std::strlen(value);
    auto result = std::from_chars(value, end, out);
    return result.ec == std::errc{} && result.ptr == end;
}
// Play the levels in this file instead of the standard ones.
static bool open(const char *path) {
    size_t length;
    char *text = static_cast<char *>(SDL_LoadFile(path, &length));
    if (!text) {
        error();
        return false;
    }
    if (length > 1 << 20) {
        SDL_free(text);
        std::fprintf(stderr, "%s: The file is too big\n", path);
        return false;
    }
    const Fault fault = choose(text, long(length));
    SDL_free(text);
    if (fault)
        std::fprintf(stderr, "%s, line %d: %s\n", path, fault.line, fault.message);
    return !fault;
}
int main(int argc, char **argv) {
    bool smoke = false;
    int startLevel = 1, colours = 65536;
    const char *edit = nullptr;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--smoke")) {
            smoke = true;
        } else if (!std::strcmp(argv[i], "--level")) {
            // Check it once the levels are known.
            if (!number(argc, argv, i, startLevel))
                startLevel = 0;
        } else if (!std::strcmp(argv[i], "--levels")) {
            if (++i == argc) {
                std::fprintf(stderr, "--levels requires the name of a file\n");
                return 2;
            }
            if (!open(argv[i]))
                return 2;
        } else if (!std::strcmp(argv[i], "--edit")) {
            if (++i == argc) {
                std::fprintf(stderr, "--edit requires the name of a file\n");
                return 2;
            }
            edit = argv[i];
        } else if (!std::strcmp(argv[i], "--colours")) {
            if (!number(argc, argv, i, colours) || 
                (colours != 16 && colours != 256 && colours != 65536)) {
                std::fprintf(stderr, "--colours requires 16, 256 or 65536\n");
                return 2;
            }
        }
    }
#ifdef __EMSCRIPTEN__ // Nobody would see the message on a web page, so choose the nearest level.
    startLevel = SDL_clamp(startLevel, 1, Game::levelCount());
#endif
    if (startLevel < 1 || (!edit && startLevel > Game::levelCount())) {
        std::fprintf(stderr, "--level requires a number from 1 to %d\n", Game::levelCount());
        return 2;
    }
    Editor editor;
    if (edit && !editor.open(edit)) {
        std::fprintf(stderr, "%s, %s\n", edit, editor.message.c_str());
        return 2;
    }
    if (!SDL_Init(SDL_INIT_VIDEO))
        return error();
    SDL_Window *window = nullptr;
    SDL_Renderer *renderer = nullptr;
    if (!SDL_CreateWindowAndRenderer("Cow Attack", edit ? 3 * editorWidth : 960, 600, SDL_WINDOW_RESIZABLE, &window,
                                     &renderer))
        return error();
    int result;
    if (edit) {
        editor.go(startLevel - 1);
        result = EditorWindow(window, renderer, editor, colours).run(smoke) ? 0 : error();
    } else {
        auto run = colours == 16 ? start<16> : colours == 256 ? start<256> : start<65536>;
        result = run(renderer, smoke, startLevel);
    }
    SDL_ShowCursor();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return result;
}
