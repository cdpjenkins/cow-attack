#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "desktop/audio.hpp"
#include "desktop/screen.hpp"
#include "game/level.hpp"
#include <algorithm>
#include <charconv>
#include <cstdio>
#include <cstring>

using namespace cow;
static int error() {
    std::fprintf(stderr, "Cow Attack: %s\n", SDL_GetError());
    return 1;
}
template <int Colours> static int play(SDL_Renderer *renderer, bool smoke, int startLevel) {
    if (!SDL_SetRenderLogicalPresentation(renderer, 320, 200, SDL_LOGICAL_PRESENTATION_LETTERBOX))
        return error();
    static DesktopScreen<Colours> screen;
    if (!screen.init(renderer))
        return error();
    SDL_HideCursor();
    Game game(SDL_GetTicksNS());
    if (startLevel != 1) {
        game.level = startLevel - 1;
        game.load();
    }
    const int start = game.player.x;
    DesktopAudio audio;
    if (smoke && !audio.ready())
        return error();
    audio.play(game.sounds);
    Input in;
    Uint64 next = SDL_GetTicks();
    int frames = 0;
    for (;;) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT)
                return 0;
            if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat) {
                if (event.key.key == SDLK_ESCAPE)
                    return 0;
                if (event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER)
                    in.enter = true;
                if (event.key.key == SDLK_SPACE)
                    in.cycle = true;
            }
            if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button == SDL_BUTTON_LEFT)
                in.fire = true;
        }
        Uint64 now = SDL_GetTicks();
        if (now < next) {
            SDL_Delay(1);
            continue;
        }
        auto key = SDL_GetKeyboardState(nullptr);
        in.dx = (key[SDL_SCANCODE_D] || key[SDL_SCANCODE_RIGHT]) -
                (key[SDL_SCANCODE_A] || key[SDL_SCANCODE_LEFT]);
        in.dy = (key[SDL_SCANCODE_S] || key[SDL_SCANCODE_DOWN]) -
                (key[SDL_SCANCODE_W] || key[SDL_SCANCODE_UP]);
        float x, y;
        auto buttons = SDL_GetMouseState(&x, &y);
        SDL_RenderCoordinatesFromWindow(renderer, x, y, &x, &y);
        in.aim = at(std::clamp(int(x), 0, 319), std::clamp(int(y) - hud, 0, height - 1));
        if (smoke) {
            in.enter = frames == 0;
            in.fire = true;
            in.dx = 1;
        }
        if (now - next > 200)
            next = now;
        do {
            in.fire |= (buttons & SDL_BUTTON_LMASK) != 0;
            game.tick(in);
            audio.play(game.sounds);
            in.enter = in.fire = in.cycle = false;
            next += 1000 / hz;
        } while (next <= now);
        if (!screen.show(renderer, game))
            return error();
        if (smoke && ++frames == 5)
            return game.level + 1 == startLevel && game.player.x > start ? 0 : 1;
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
    // Anything longer cannot be a file of levels.
    const Fault fault = choose(text, long(std::min<size_t>(length, 1 << 20)));
    SDL_free(text);
    if (fault)
        std::fprintf(stderr, "%s, line %d: %s\n", path, fault.line, fault.message);
    return !fault;
}
int main(int argc, char **argv) {
    bool smoke = false;
    int startLevel = 1, colours = 65536;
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
        } else if (!std::strcmp(argv[i], "--colours")) {
            if (!number(argc, argv, i, colours) || 
                (colours != 16 && colours != 256 && colours != 65536)) {
                std::fprintf(stderr, "--colours requires 16, 256 or 65536\n");
                return 2;
            }
        }
    }
    if (startLevel < 1 || startLevel > Game::levelCount()) {
        std::fprintf(stderr, "--level requires a number from 1 to %d\n", Game::levelCount());
        return 2;
    }
    if (!SDL_Init(SDL_INIT_VIDEO))
        return error();
    SDL_Window *window = nullptr;
    SDL_Renderer *renderer = nullptr;
    if (!SDL_CreateWindowAndRenderer("Cow Attack", 960, 600, SDL_WINDOW_RESIZABLE, &window,
                                     &renderer))
        return error();
    auto start = colours == 16 ? play<16> : colours == 256 ? play<256> : play<65536>;
    int result = start(renderer, smoke, startLevel);
    SDL_ShowCursor();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return result;
}
