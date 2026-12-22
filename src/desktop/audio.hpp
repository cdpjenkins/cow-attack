#pragma once
#include "audio/mixer.hpp"
#include <SDL3/SDL.h>

namespace cow {
class DesktopAudio {
    SDL_AudioStream *stream = nullptr;
    Mixer mixer;

  public:
    DesktopAudio() {
        SDL_AudioSpec format{SDL_AUDIO_S16, 1, sampleRate};
        if (SDL_InitSubSystem(SDL_INIT_AUDIO))
            stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &format,
                                               nullptr, nullptr);
        if (!stream || !SDL_ResumeAudioStreamDevice(stream)) {
            SDL_Log("Audio unavailable: %s", SDL_GetError());
            if (stream)
                SDL_DestroyAudioStream(stream);
            stream = nullptr;
        }
    }
    ~DesktopAudio() {
        if (stream)
            SDL_DestroyAudioStream(stream);
    }
    bool ready() const { return stream != nullptr; }
    void play(unsigned cues) {
        if (!stream)
            return;
        mixer.trigger(cues);
        // Top up to 60 ms. Catch-up ticks must not accumulate queued silence.
        int16_t samples[sampleRate * 60 / 1000];
        int queued = SDL_GetAudioStreamQueued(stream);
        if (queued >= 0 && queued < int(sizeof samples)) {
            int frames = (sizeof samples - queued) / sizeof *samples;
            mixer.render(samples, frames);
            SDL_PutAudioStreamData(stream, samples, frames * sizeof *samples);
        }
    }
};
} // namespace cow
