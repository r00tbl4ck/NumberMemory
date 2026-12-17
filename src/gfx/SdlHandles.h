#pragma once
#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <memory>

namespace nm {

// RAII owners for SDL resources.
struct SdlDeleter {
    void operator()(SDL_Window* p) const { if (p) SDL_DestroyWindow(p); }
    void operator()(SDL_Renderer* p) const { if (p) SDL_DestroyRenderer(p); }
    void operator()(SDL_Texture* p) const { if (p) SDL_DestroyTexture(p); }
    void operator()(SDL_Surface* p) const { if (p) SDL_DestroySurface(p); }
    void operator()(SDL_AudioStream* p) const { if (p) SDL_DestroyAudioStream(p); }
    void operator()(TTF_Font* p) const { if (p) TTF_CloseFont(p); }
};

using WindowPtr = std::unique_ptr<SDL_Window, SdlDeleter>;
using RendererPtr = std::unique_ptr<SDL_Renderer, SdlDeleter>;
using TexturePtr = std::unique_ptr<SDL_Texture, SdlDeleter>;
using SurfacePtr = std::unique_ptr<SDL_Surface, SdlDeleter>;
using AudioStreamPtr = std::unique_ptr<SDL_AudioStream, SdlDeleter>;
using FontPtr = std::unique_ptr<TTF_Font, SdlDeleter>;

} // namespace nm
