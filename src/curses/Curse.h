#pragma once
#include "core/Random.h"
#include "core/TimeSource.h"
#include "core/Types.h"
#include "logic/AnswerField.h"
#include "logic/SequenceGenerator.h"
#include <string>

namespace nm {

class UIManager;
struct GameConfig;

enum class CurseId {
    Letters,
    SpecialCharacters,
    CaseSensitive,
    ReverseInput,
    ExtraDigit,
    UpsideDown,
    MemoryLeak,
    PhantomEcho,
    CorruptedInput,
    Blindfolded,
    PhantomCursors,
    ShatteredScreen,
    FlyingDistractions,
    UnstableInterface,
    SystemIntrusion,
    Count
};
inline constexpr int kCurseCount = static_cast<int>(CurseId::Count);

// Phase of a SchizoMem round, shared with curses so they can react to it.
enum class RoundPhase { Intro, Memorize, Answer, Feedback };

// How the sequence should be drawn this frame. Reset every frame and then
// modified by curses (e.g. Upside Down).
struct SequenceStyle {
    double angle = 0.0;
    SDL_FlipMode flip = SDL_FLIP_NONE;
    float jitter = 0.f;
};

// The data a curse is allowed to see and modify. Deliberately does NOT expose
// the round countdown: curses can never pause, stop or modify the timer.
struct CurseContext {
    CurseContext(Rng& r, const TimeSource& t) : rng(r), time(t) {}

    Rng& rng;
    const TimeSource& time;
    SDL_FRect bounds{0.f, 0.f, static_cast<float>(kLogicalWidth), static_cast<float>(kLogicalHeight)};

    RoundPhase phase = RoundPhase::Intro;
    int level = 1;
    std::string sequence;
    std::string previousSequence;
    AnswerField* answer = nullptr;

    SDL_FRect inputBoxHome{440.f, 400.f, 400.f, 78.f};
    SDL_FRect inputBox{440.f, 400.f, 400.f, 78.f};
    Vec2 mouse{};
    double memorizeFraction = 0.0; // elapsed fraction of memorization (0..1)

    // Per-frame outputs (reset by the owner every frame before curse updates).
    SequenceStyle sequenceStyle;
    float screenShake = 0.f;
    float distortion = 0.f; // 0..1, drives post-processing glitches
    bool requestHack = false;

    void resetFrameOutputs() {
        sequenceStyle = {};
        screenShake = 0.f;
        distortion = 0.f;
    }
};

// Base class of every curse. Each curse owns its own activation, update,
// rendering and cleanup logic and only communicates through CurseContext.
class Curse {
public:
    explicit Curse(CurseId id) : id_(id) {}
    virtual ~Curse() = default;
    Curse(const Curse&) = delete;
    Curse& operator=(const Curse&) = delete;

    CurseId id() const { return id_; }

    virtual void activate(CurseContext&) {}
    virtual void deactivate(CurseContext&) {}

    // Sequence generation modifiers.
    virtual void modifySpec(SequenceSpec&) const {}

    virtual void onRoundStart(CurseContext&) {}
    virtual void onPhaseChanged(CurseContext&, RoundPhase) {}
    virtual void update(CurseContext&, double /*dt*/) {}
    virtual void onDamage(CurseContext&) {}

    // Rendering hooks: underlay draws below the HUD, overlay above everything.
    virtual void renderUnderlay(UIManager&, const CurseContext&) const {}
    virtual void renderOverlay(UIManager&, const CurseContext&) const {}

    // Input rules.
    virtual char transformInput(char c) const { return c; }
    virtual bool masksInput() const { return false; }
    virtual bool blocksBackspace() const { return false; }
    virtual bool reversesAnswer() const { return false; }
    virtual bool caseSensitive() const { return false; }

private:
    CurseId id_;
};

} // namespace nm
