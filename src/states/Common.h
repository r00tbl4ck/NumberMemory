#pragma once
#include "core/Random.h"
#include "gfx/UIManager.h"
#include <string>

namespace nm {

class Game;

// Shared look-and-feel helpers for screens.
namespace look {
void basicBackground(UIManager& ui, double t);
void schizoBackground(UIManager& ui, Rng& rng, double t, float intensity);
void menuBackground(UIManager& ui, Rng& rng, double t);
// Large title with chromatic glitch offsets.
void glitchTitle(UIManager& ui, Rng& rng, const std::string& text, Vec2 center, double t, float glitchAmount, Font font = Font::Title);
void panel(UIManager& ui, const SDL_FRect& r, bool danger = false);
void hearts(UIManager& ui, Vec2 pos, int health, int maxHealth, double t);
void progressBar(UIManager& ui, const SDL_FRect& r, float fraction, Color fill);
std::string formatSeconds(double s, int decimals = 2);
} // namespace look

} // namespace nm

namespace nm::look {
// Picks the largest monospace font that fits `maxWidth`.
Font fitMono(UIManager& ui, const std::string& s, float maxWidth);
// Draws expected vs given answer, colouring mismatching characters.
void comparison(UIManager& ui, const std::string& expected, const std::string& given, float centerX, float y,
                bool compact = false);
// Shared answer box drawing used by both modes.
void answerBox(UIManager& ui, const SDL_FRect& r, const std::string& display, double t, bool focused, bool danger);
} // namespace nm::look
