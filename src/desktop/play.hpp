#pragma once
#include "desktop/audio.hpp"
#include "desktop/screen.hpp"
#include <algorithm>

namespace cow {
// Why play stopped
enum class Ending { Escape, Close, Error, Tested };

// Run the game until the player leaves. A smoke test plays a few frames by itself.
template <int Colours> Ending play(SDL_Renderer *renderer, Game &game, bool smoke) {
    // Keep the texture, as the editor plays many times.
    static DesktopScreen<Colours> screen;
    static bool ready = false;
    if (!SDL_SetRenderLogicalPresentation(renderer, width, screenHeight, SDL_LOGICAL_PRESENTATION_LETTERBOX))
        return Ending::Error;
    if (!ready && !screen.init(renderer))
        return Ending::Error;
    ready = true;
    screen.reset();
    DesktopAudio audio;
    if (smoke && !audio.ready())
        return Ending::Error;
    audio.play(game.sounds);
    Input in;
    Uint64 next = SDL_GetTicks();
    int frames = 0;
    for (;;) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT)
                return Ending::Close;
            if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat) {
#ifndef __EMSCRIPTEN__ // Quitting would leave a dead canvas on the page.
                if (event.key.key == SDLK_ESCAPE)
                    return Ending::Escape;
#endif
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
        in.aim = at(std::clamp(int(x), 0, width - 1), std::clamp(int(y) - hud, 0, height - 1));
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
        } while (next <= now && !smoke); // A test must look the same however busy the computer is.
        if (!screen.show(renderer, game))
            return Ending::Error;
        if (smoke && ++frames == 5)
            return Ending::Tested;
    }
}
} // namespace cow
