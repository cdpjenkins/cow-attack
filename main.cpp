#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "view/view.hpp"
#include "desktop/audio.hpp"
#include <algorithm>
#include <cstdio>
#include <cstring>

using namespace cow;
static uint16_t pixels[320 * 200];
static int error() {
    std::fprintf(stderr, "Cow Attack: %s\n", SDL_GetError());
    return 1;
}
static int play(SDL_Renderer *renderer, bool smoke) {
    if (!SDL_SetRenderLogicalPresentation(renderer, 320, 200, SDL_LOGICAL_PRESENTATION_LETTERBOX))
        return error();
    auto texture =
        SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB565, SDL_TEXTUREACCESS_STREAMING, 320, 200);
    if (!texture || !SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST))
        return error();
    SDL_HideCursor();
    Canvas canvas;
    canvas.init(pixels);
    Game game(SDL_GetTicksNS());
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
        canvas.render(game);
        if (!SDL_UpdateTexture(texture, nullptr, pixels, 640) || !SDL_RenderClear(renderer) ||
            !SDL_RenderTexture(renderer, texture, nullptr, nullptr) || !SDL_RenderPresent(renderer))
            return error();
        if (smoke && ++frames == 5)
            return game.player.x > 160 * scale ? 0 : 1;
    }
}
int main(int argc, char **argv) {
    bool smoke = argc == 2 && !std::strcmp(argv[1], "--smoke");
    if (!SDL_Init(SDL_INIT_VIDEO))
        return error();
    SDL_Window *window = nullptr;
    SDL_Renderer *renderer = nullptr;
    if (!SDL_CreateWindowAndRenderer("Cow Attack", 960, 600, SDL_WINDOW_RESIZABLE, &window,
                                     &renderer))
        return error();
    int result = play(renderer, smoke);
    SDL_ShowCursor();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return result;
}
