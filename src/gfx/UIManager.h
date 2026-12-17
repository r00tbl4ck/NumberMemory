#pragma once
#include "core/Random.h"
#include "core/Types.h"
#include "gfx/SdlHandles.h"
#include <array>
#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

namespace nm {

enum class Font { Small, Body, BodyBold, Heading, Title, Mono, MonoLarge, MonoHuge, Count };
enum class Align { Left, Center, Right };

// Rendering front-end: fonts, cached text textures and drawing primitives.
// Owns no game logic.
class UIManager {
public:
    UIManager(SDL_Renderer* renderer, const std::filesystem::path& fontDir);
    ~UIManager();
    UIManager(const UIManager&) = delete;
    UIManager& operator=(const UIManager&) = delete;

    bool ok() const { return ok_; }
    const std::string& error() const { return error_; }
    SDL_Renderer* renderer() const { return renderer_; }

    void beginFrame();

    // --- Text ---
    Vec2 measure(Font font, const std::string& text);
    // Draws text with its anchor at (x, y) top, aligned horizontally.
    void text(Font font, const std::string& s, float x, float y, Color c, Align align = Align::Left);
    // Draws text centred on `center`, optionally rotated / flipped / scaled.
    void textCentered(Font font, const std::string& s, Vec2 center, Color c, double angle = 0.0,
                      SDL_FlipMode flip = SDL_FLIP_NONE, float scale = 1.f);
    // Word-wrapped text; returns height used.
    float textWrapped(Font font, const std::string& s, float x, float y, float width, Color c);

    // --- Primitives ---
    void fillRect(const SDL_FRect& r, Color c);
    void rect(const SDL_FRect& r, Color c, float thickness = 1.f);
    void line(Vec2 a, Vec2 b, Color c, float thickness = 1.f);
    void fillCircle(Vec2 center, float radius, Color c, int segments = 28);
    void ring(Vec2 center, float radius, Color c, float thickness = 2.f, int segments = 40);
    void polygon(const std::vector<Vec2>& pts, Color c); // triangle fan
    void triangle(Vec2 a, Vec2 b, Vec2 c, Color col);
    void gradientRect(const SDL_FRect& r, Color top, Color bottom);
    void glow(const SDL_FRect& r, Color c, float spread = 14.f);

    // --- Atmosphere ---
    void noise(Rng& rng, int count, Color c);
    void scanlines(float alpha);
    void vignette(float alpha);

private:
    struct CachedText {
        TexturePtr texture;
        int w = 0;
        int h = 0;
        std::uint64_t lastUsed = 0;
    };
    CachedText* getText(Font font, const std::string& s);
    void buildVignette();

    SDL_Renderer* renderer_;
    std::array<FontPtr, static_cast<size_t>(Font::Count)> fonts_{};
    std::unordered_map<std::string, CachedText> cache_;
    TexturePtr vignette_;
    std::uint64_t frame_ = 0;
    bool ok_ = false;
    std::string error_;
};

} // namespace nm
