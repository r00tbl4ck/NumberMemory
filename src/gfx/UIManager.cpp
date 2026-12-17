#include "gfx/UIManager.h"
#include <cmath>
#include <numbers>

namespace nm {

namespace {
struct FontDef {
    const char* file;
    float size;
};
constexpr std::array<FontDef, static_cast<size_t>(Font::Count)> kFontDefs{{
    {"NotoSans-Regular.ttf", 16.f},
    {"NotoSans-Regular.ttf", 21.f},
    {"NotoSans-Bold.ttf", 21.f},
    {"NotoSans-Bold.ttf", 34.f},
    {"NotoSans-Black.ttf", 84.f},
    {"NotoSansMono-Bold.ttf", 26.f},
    {"NotoSansMono-Bold.ttf", 44.f},
    {"NotoSansMono-Bold.ttf", 78.f},
}};
} // namespace

UIManager::UIManager(SDL_Renderer* renderer, const std::filesystem::path& fontDir) : renderer_(renderer) {
    if (!TTF_WasInit() && !TTF_Init()) {
        error_ = std::string("TTF_Init failed: ") + SDL_GetError();
        return;
    }
    for (size_t i = 0; i < kFontDefs.size(); ++i) {
        const auto path = (fontDir / kFontDefs[i].file).string();
        fonts_[i].reset(TTF_OpenFont(path.c_str(), kFontDefs[i].size));
        if (!fonts_[i]) {
            error_ = "Failed to load font " + path + ": " + SDL_GetError();
            return;
        }
    }
    SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);
    buildVignette();
    ok_ = true;
}

UIManager::~UIManager() {
    cache_.clear();
    for (auto& f : fonts_) f.reset();
    vignette_.reset();
}

void UIManager::beginFrame() {
    ++frame_;
    if (frame_ % 120 == 0) {
        for (auto it = cache_.begin(); it != cache_.end();) {
            if (frame_ - it->second.lastUsed > 240) it = cache_.erase(it);
            else ++it;
        }
    }
}

UIManager::CachedText* UIManager::getText(Font font, const std::string& s) {
    if (s.empty() || !ok_) return nullptr;
    std::string key;
    key.reserve(s.size() + 2);
    key += static_cast<char>('A' + static_cast<int>(font));
    key += '|';
    key += s;
    auto it = cache_.find(key);
    if (it == cache_.end()) {
        SurfacePtr surf(TTF_RenderText_Blended(fonts_[static_cast<size_t>(font)].get(), s.c_str(), 0, SDL_Color{255, 255, 255, 255}));
        if (!surf) return nullptr;
        CachedText ct;
        ct.texture.reset(SDL_CreateTextureFromSurface(renderer_, surf.get()));
        if (!ct.texture) return nullptr;
        ct.w = surf->w;
        ct.h = surf->h;
        SDL_SetTextureBlendMode(ct.texture.get(), SDL_BLENDMODE_BLEND);
        it = cache_.emplace(std::move(key), std::move(ct)).first;
    }
    it->second.lastUsed = frame_;
    return &it->second;
}

Vec2 UIManager::measure(Font font, const std::string& s) {
    if (s.empty() || !ok_) return {0.f, 0.f};
    int w = 0, h = 0;
    TTF_GetStringSize(fonts_[static_cast<size_t>(font)].get(), s.c_str(), 0, &w, &h);
    return {static_cast<float>(w), static_cast<float>(h)};
}

void UIManager::text(Font font, const std::string& s, float x, float y, Color c, Align align) {
    CachedText* t = getText(font, s);
    if (!t) return;
    float dx = x;
    if (align == Align::Center) dx = x - t->w * 0.5f;
    else if (align == Align::Right) dx = x - static_cast<float>(t->w);
    SDL_SetTextureColorMod(t->texture.get(), c.r, c.g, c.b);
    SDL_SetTextureAlphaMod(t->texture.get(), c.a);
    SDL_FRect dst{std::round(dx), std::round(y), static_cast<float>(t->w), static_cast<float>(t->h)};
    SDL_RenderTexture(renderer_, t->texture.get(), nullptr, &dst);
}

void UIManager::textCentered(Font font, const std::string& s, Vec2 center, Color c, double angle, SDL_FlipMode flip,
                             float scale) {
    CachedText* t = getText(font, s);
    if (!t) return;
    SDL_SetTextureColorMod(t->texture.get(), c.r, c.g, c.b);
    SDL_SetTextureAlphaMod(t->texture.get(), c.a);
    const float w = t->w * scale, h = t->h * scale;
    SDL_FRect dst{center.x - w * 0.5f, center.y - h * 0.5f, w, h};
    if (angle == 0.0 && flip == SDL_FLIP_NONE) SDL_RenderTexture(renderer_, t->texture.get(), nullptr, &dst);
    else SDL_RenderTextureRotated(renderer_, t->texture.get(), nullptr, &dst, angle, nullptr, flip);
}

float UIManager::textWrapped(Font font, const std::string& s, float x, float y, float width, Color c) {
    std::string line, word;
    float cy = y;
    const float lh = measure(font, "Ag").y + 2.f;
    auto flush = [&]() {
        if (!line.empty()) text(font, line, x, cy, c);
        cy += lh;
        line.clear();
    };
    for (size_t i = 0; i <= s.size(); ++i) {
        const char ch = i < s.size() ? s[i] : ' ';
        if (ch == ' ' || ch == '\n') {
            if (!word.empty()) {
                std::string candidate = line.empty() ? word : line + " " + word;
                if (measure(font, candidate).x > width && !line.empty()) {
                    flush();
                    line = word;
                } else {
                    line = candidate;
                }
                word.clear();
            }
            if (ch == '\n') flush();
        } else {
            word += ch;
        }
    }
    if (!line.empty()) flush();
    return cy - y;
}

void UIManager::fillRect(const SDL_FRect& r, Color c) {
    SDL_SetRenderDrawColor(renderer_, c.r, c.g, c.b, c.a);
    SDL_RenderFillRect(renderer_, &r);
}

void UIManager::rect(const SDL_FRect& r, Color c, float t) {
    if (t <= 1.f) {
        SDL_SetRenderDrawColor(renderer_, c.r, c.g, c.b, c.a);
        SDL_RenderRect(renderer_, &r);
        return;
    }
    fillRect({r.x, r.y, r.w, t}, c);
    fillRect({r.x, r.y + r.h - t, r.w, t}, c);
    fillRect({r.x, r.y + t, t, r.h - 2 * t}, c);
    fillRect({r.x + r.w - t, r.y + t, t, r.h - 2 * t}, c);
}

void UIManager::line(Vec2 a, Vec2 b, Color c, float thickness) {
    if (thickness <= 1.f) {
        SDL_SetRenderDrawColor(renderer_, c.r, c.g, c.b, c.a);
        SDL_RenderLine(renderer_, a.x, a.y, b.x, b.y);
        return;
    }
    const Vec2 d = (b - a).normalized();
    const Vec2 n{-d.y * thickness * 0.5f, d.x * thickness * 0.5f};
    const SDL_FColor fc = c.fcolor();
    SDL_Vertex v[4] = {{{a.x + n.x, a.y + n.y}, fc, {0, 0}},
                       {{b.x + n.x, b.y + n.y}, fc, {0, 0}},
                       {{b.x - n.x, b.y - n.y}, fc, {0, 0}},
                       {{a.x - n.x, a.y - n.y}, fc, {0, 0}}};
    const int idx[6] = {0, 1, 2, 0, 2, 3};
    SDL_RenderGeometry(renderer_, nullptr, v, 4, idx, 6);
}

void UIManager::fillCircle(Vec2 center, float radius, Color c, int segments) {
    std::vector<SDL_Vertex> verts;
    std::vector<int> idx;
    verts.reserve(static_cast<size_t>(segments) + 1);
    const SDL_FColor fc = c.fcolor();
    verts.push_back({{center.x, center.y}, fc, {0, 0}});
    for (int i = 0; i <= segments; ++i) {
        const float a = static_cast<float>(i) / segments * 2.f * std::numbers::pi_v<float>;
        verts.push_back({{center.x + std::cos(a) * radius, center.y + std::sin(a) * radius}, fc, {0, 0}});
    }
    for (int i = 1; i <= segments; ++i) {
        idx.push_back(0);
        idx.push_back(i);
        idx.push_back(i + 1);
    }
    SDL_RenderGeometry(renderer_, nullptr, verts.data(), static_cast<int>(verts.size()), idx.data(),
                       static_cast<int>(idx.size()));
}

void UIManager::ring(Vec2 center, float radius, Color c, float thickness, int segments) {
    for (int i = 0; i < segments; ++i) {
        const float a0 = static_cast<float>(i) / segments * 2.f * std::numbers::pi_v<float>;
        const float a1 = static_cast<float>(i + 1) / segments * 2.f * std::numbers::pi_v<float>;
        line({center.x + std::cos(a0) * radius, center.y + std::sin(a0) * radius},
             {center.x + std::cos(a1) * radius, center.y + std::sin(a1) * radius}, c, thickness);
    }
}

void UIManager::polygon(const std::vector<Vec2>& pts, Color c) {
    if (pts.size() < 3) return;
    std::vector<SDL_Vertex> verts;
    std::vector<int> idx;
    const SDL_FColor fc = c.fcolor();
    for (const auto& p : pts) verts.push_back({{p.x, p.y}, fc, {0, 0}});
    for (int i = 1; i + 1 < static_cast<int>(pts.size()); ++i) {
        idx.push_back(0);
        idx.push_back(i);
        idx.push_back(i + 1);
    }
    SDL_RenderGeometry(renderer_, nullptr, verts.data(), static_cast<int>(verts.size()), idx.data(),
                       static_cast<int>(idx.size()));
}

void UIManager::triangle(Vec2 a, Vec2 b, Vec2 c, Color col) { polygon({a, b, c}, col); }

void UIManager::gradientRect(const SDL_FRect& r, Color top, Color bottom) {
    const SDL_FColor t = top.fcolor(), b = bottom.fcolor();
    SDL_Vertex v[4] = {{{r.x, r.y}, t, {0, 0}},
                       {{r.x + r.w, r.y}, t, {0, 0}},
                       {{r.x + r.w, r.y + r.h}, b, {0, 0}},
                       {{r.x, r.y + r.h}, b, {0, 0}}};
    const int idx[6] = {0, 1, 2, 0, 2, 3};
    SDL_RenderGeometry(renderer_, nullptr, v, 4, idx, 6);
}

void UIManager::glow(const SDL_FRect& r, Color c, float spread) {
    const int steps = 6;
    for (int i = steps; i >= 1; --i) {
        const float s = spread * static_cast<float>(i) / steps;
        const float a = (1.f - static_cast<float>(i) / (steps + 1)) * 0.18f;
        rect({r.x - s, r.y - s, r.w + 2 * s, r.h + 2 * s}, c.withAlphaF(a), 2.f);
    }
}

void UIManager::noise(Rng& rng, int count, Color c) {
    std::vector<SDL_FPoint> pts(static_cast<size_t>(count));
    for (auto& p : pts) p = {rng.realf(0.f, kLogicalWidth), rng.realf(0.f, kLogicalHeight)};
    SDL_SetRenderDrawColor(renderer_, c.r, c.g, c.b, c.a);
    SDL_RenderPoints(renderer_, pts.data(), count);
}

void UIManager::scanlines(float alpha) {
    if (alpha <= 0.f) return;
    SDL_SetRenderDrawColor(renderer_, 0, 0, 0, static_cast<Uint8>(std::clamp(alpha, 0.f, 1.f) * 255));
    for (int y = 0; y < kLogicalHeight; y += 3) SDL_RenderLine(renderer_, 0, static_cast<float>(y), kLogicalWidth, static_cast<float>(y));
}

void UIManager::buildVignette() {
    const int w = 320, h = 180;
    SurfacePtr surf(SDL_CreateSurface(w, h, SDL_PIXELFORMAT_RGBA32));
    if (!surf) return;
    auto* px = static_cast<Uint8*>(surf->pixels);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const float nx = (x + 0.5f) / w * 2.f - 1.f;
            const float ny = (y + 0.5f) / h * 2.f - 1.f;
            const float d = std::sqrt(nx * nx * 0.8f + ny * ny);
            const float a = std::clamp((d - 0.55f) / 0.75f, 0.f, 1.f);
            Uint8* p = px + y * surf->pitch + x * 4;
            p[0] = p[1] = p[2] = 0;
            p[3] = static_cast<Uint8>(a * a * 255);
        }
    }
    vignette_.reset(SDL_CreateTextureFromSurface(renderer_, surf.get()));
    if (vignette_) SDL_SetTextureBlendMode(vignette_.get(), SDL_BLENDMODE_BLEND);
}

void UIManager::vignette(float alpha) {
    if (!vignette_ || alpha <= 0.f) return;
    SDL_SetTextureAlphaMod(vignette_.get(), static_cast<Uint8>(std::clamp(alpha, 0.f, 1.f) * 255));
    SDL_FRect dst{0, 0, kLogicalWidth, kLogicalHeight};
    SDL_RenderTexture(renderer_, vignette_.get(), nullptr, &dst);
}

} // namespace nm
