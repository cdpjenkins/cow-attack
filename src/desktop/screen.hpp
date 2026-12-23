#pragma once
#include "view/decode.hpp"
#include <SDL3/SDL.h>

namespace cow {
// Draw in an Atari screen layout, then show it the way the video chip would.
template <int Colours> class DesktopScreen {
    static constexpr bool direct = Colours == 65536;
    Canvas<Colours> canvas;
    uint16_t memory[Surface<Colours>::words]{};
    uint8_t indices[direct ? 1 : width * screenHeight];
    uint32_t rgb[direct ? 1 : width * screenHeight];
    SDL_Texture *texture = nullptr;

  public:
    bool init(SDL_Renderer *renderer) {
        canvas.init(memory);
        texture = SDL_CreateTexture(renderer,
                                    direct ? SDL_PIXELFORMAT_RGB565 : SDL_PIXELFORMAT_XRGB8888,
                                    SDL_TEXTUREACCESS_STREAMING, width, screenHeight);
        return texture && SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
    }
    bool show(SDL_Renderer *renderer, const Game &game) {
        canvas.render(game);
        bool updated;
        if constexpr (direct) {
            updated = SDL_UpdateTexture(texture, nullptr, memory, width * sizeof *memory);
        } else {
            decode<Colours>(memory, indices);
            auto palette = Surface<Colours>::palette();
            for (int i = 0; i < width * screenHeight; ++i)
                rgb[i] = palette[indices[i]];
            updated = SDL_UpdateTexture(texture, nullptr, rgb, width * sizeof *rgb);
        }
        return updated && SDL_RenderClear(renderer) &&
               SDL_RenderTexture(renderer, texture, nullptr, nullptr) &&
               SDL_RenderPresent(renderer);
    }
};
} // namespace cow
