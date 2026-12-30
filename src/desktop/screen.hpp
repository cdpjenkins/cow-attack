#pragma once
#include "view/decode.hpp"
#include <SDL3/SDL.h>

namespace cow {
// Memory in an Atari screen layout, shown the way the video chip would.
template <int Colours> struct Picture {
    static constexpr bool direct = Colours == 65536;
    Canvas<Colours> canvas;
    uint16_t memory[Surface<Colours>::words]{};
    SDL_Texture *texture = nullptr;

    bool init(SDL_Renderer *renderer) {
        canvas.init(memory);
        texture = SDL_CreateTexture(renderer,
                                    direct ? SDL_PIXELFORMAT_RGB565 : SDL_PIXELFORMAT_XRGB8888,
                                    SDL_TEXTUREACCESS_STREAMING, width, screenHeight);
        return texture && SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
    }
    // Send what is in memory to the texture.
    bool update() {
        if constexpr (direct) {
            return SDL_UpdateTexture(texture, nullptr, memory, width * sizeof *memory);
        } else {
            decode<Colours>(memory, indices);
            auto palette = Surface<Colours>::palette();
            for (int i = 0; i < width * screenHeight; ++i)
                rgb[i] = palette[indices[i]];
            return SDL_UpdateTexture(texture, nullptr, rgb, width * sizeof *rgb);
        }
    }

  private:
    uint8_t indices[direct ? 1 : width * screenHeight];
    uint32_t rgb[direct ? 1 : width * screenHeight];
};
template <int Colours> class DesktopScreen {
    Picture<Colours> picture;

  public:
    bool init(SDL_Renderer *renderer) { return picture.init(renderer); }
    // Paint everything afresh, as the editor may have drawn on the shared field since.
    void reset() { picture.canvas.init(picture.memory); }
    bool show(SDL_Renderer *renderer, const Game &game) {
        picture.canvas.render(game);
        return picture.update() && SDL_RenderClear(renderer) &&
               SDL_RenderTexture(renderer, picture.texture, nullptr, nullptr) &&
               SDL_RenderPresent(renderer);
    }
};
} // namespace cow
