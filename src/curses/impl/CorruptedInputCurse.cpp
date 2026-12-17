#include "curses/Curses.h"
#include "gfx/UIManager.h"
#include <algorithm>
#include <numeric>

namespace nm {

void CorruptedInputCurse::activate(CurseContext& ctx) { reshuffle(ctx); }
void CorruptedInputCurse::onRoundStart(CurseContext& ctx) { reshuffle(ctx); }

void CorruptedInputCurse::reshuffle(CurseContext& ctx) {
    for (int i = 0; i < 10; ++i) map_[static_cast<size_t>(i)] = static_cast<char>('0' + i);
    // Pairwise swaps keep the mapping readable: 2 <-> 8 etc.
    std::array<int, 10> digits{};
    std::iota(digits.begin(), digits.end(), 0);
    ctx.rng.shuffle(digits.begin(), digits.end());
    const int pairs = std::clamp(2 + ctx.level / 25, 2, 4);
    for (int p = 0; p < pairs; ++p) {
        const int a = digits[static_cast<size_t>(p * 2)];
        const int b = digits[static_cast<size_t>(p * 2 + 1)];
        map_[static_cast<size_t>(a)] = static_cast<char>('0' + b);
        map_[static_cast<size_t>(b)] = static_cast<char>('0' + a);
    }
}

char CorruptedInputCurse::transformInput(char c) const {
    if (c >= '0' && c <= '9') return map_[static_cast<size_t>(c - '0')];
    return c;
}

std::vector<std::pair<char, char>> CorruptedInputCurse::swaps() const {
    std::vector<std::pair<char, char>> out;
    for (int i = 0; i < 10; ++i) {
        const char from = static_cast<char>('0' + i);
        const char to = map_[static_cast<size_t>(i)];
        if (to != from && from < to) out.emplace_back(from, to);
    }
    return out;
}

void CorruptedInputCurse::renderOverlay(UIManager& ui, const CurseContext& ctx) const {
    if (ctx.phase != RoundPhase::Answer && ctx.phase != RoundPhase::Memorize) return;
    const auto sw = swaps();
    const float w = 230.f, h = 40.f + 30.f * static_cast<float>(sw.size());
    const SDL_FRect panel{24.f, 720.f - h - 24.f, w, h};
    ui.fillRect(panel, Color{20, 6, 8, 220});
    ui.rect(panel, palette::Red.withAlpha(180));
    ui.text(Font::Small, "CORRUPTED KEYMAP", panel.x + 12.f, panel.y + 8.f, palette::Red);
    float y = panel.y + 34.f;
    for (const auto& [a, b] : sw) {
        std::string s = std::string("[") + a + "]  <->  [" + b + "]";
        ui.text(Font::Mono, s, panel.x + 14.f, y - 4.f, palette::Text);
        y += 30.f;
    }
}

} // namespace nm
