#pragma once
// Declarations of every concrete curse. Each one is implemented in its own
// translation unit under curses/impl/.
#include "core/TimerManager.h"
#include "curses/Curse.h"
#include <array>
#include <vector>

namespace nm {

class LettersCurse final : public Curse {
public:
    LettersCurse() : Curse(CurseId::Letters) {}
    void modifySpec(SequenceSpec& spec) const override;
};

class SpecialCharactersCurse final : public Curse {
public:
    SpecialCharactersCurse() : Curse(CurseId::SpecialCharacters) {}
    void modifySpec(SequenceSpec& spec) const override;
};

class CaseSensitiveCurse final : public Curse {
public:
    CaseSensitiveCurse() : Curse(CurseId::CaseSensitive) {}
    void modifySpec(SequenceSpec& spec) const override;
    bool caseSensitive() const override { return true; }
};

class ReverseInputCurse final : public Curse {
public:
    ReverseInputCurse() : Curse(CurseId::ReverseInput) {}
    bool reversesAnswer() const override { return true; }
    void renderOverlay(UIManager& ui, const CurseContext& ctx) const override;
};

class ExtraDigitCurse final : public Curse {
public:
    explicit ExtraDigitCurse(int amount) : Curse(CurseId::ExtraDigit), amount_(amount) {}
    void modifySpec(SequenceSpec& spec) const override;
    int amount() const { return amount_; }

private:
    int amount_;
};

class UpsideDownCurse final : public Curse {
public:
    enum class Mode { Rotate180, FlipVertical, Mirror };
    UpsideDownCurse() : Curse(CurseId::UpsideDown) {}
    void onRoundStart(CurseContext& ctx) override;
    void update(CurseContext& ctx, double dt) override;
    Mode mode() const { return mode_; }

private:
    Mode mode_ = Mode::Rotate180;
    double t_ = 0.0;
};

class MemoryLeakCurse final : public Curse {
public:
    MemoryLeakCurse() : Curse(CurseId::MemoryLeak) {}
    void onPhaseChanged(CurseContext& ctx, RoundPhase phase) override;
    void update(CurseContext& ctx, double dt) override;
    void deactivate(CurseContext& ctx) override;
    void renderOverlay(UIManager& ui, const CurseContext& ctx) const override;
    int leaksTriggered() const { return leaks_; }
    // Exposed for tests: forces the next update to leak.
    void forceLeakNow() { nextLeakIn_ = 0.0; }

private:
    double nextLeakIn_ = 2.0;
    double flash_ = 0.0;
    int leaks_ = 0;
    bool lastWasErase_ = false;
};

class PhantomEchoCurse final : public Curse {
public:
    PhantomEchoCurse() : Curse(CurseId::PhantomEcho) {}
    void onRoundStart(CurseContext& ctx) override;
    void update(CurseContext& ctx, double dt) override;
    void renderUnderlay(UIManager& ui, const CurseContext& ctx) const override;
    const std::string& echo() const { return echo_; }

private:
    std::string echo_;
    double t_ = 0.0;
    Vec2 drift_{};
};

class CorruptedInputCurse final : public Curse {
public:
    CorruptedInputCurse() : Curse(CurseId::CorruptedInput) {}
    void activate(CurseContext& ctx) override;
    void onRoundStart(CurseContext& ctx) override;
    char transformInput(char c) const override;
    void renderOverlay(UIManager& ui, const CurseContext& ctx) const override;
    const std::array<char, 10>& mapping() const { return map_; }
    std::vector<std::pair<char, char>> swaps() const;

private:
    void reshuffle(CurseContext& ctx);
    std::array<char, 10> map_{'0', '1', '2', '3', '4', '5', '6', '7', '8', '9'};
};

class BlindfoldedCurse final : public Curse {
public:
    BlindfoldedCurse() : Curse(CurseId::Blindfolded) {}
    bool masksInput() const override { return true; }
    bool blocksBackspace() const override { return true; }
    void renderOverlay(UIManager& ui, const CurseContext& ctx) const override;
};

class PhantomCursorsCurse final : public Curse {
public:
    struct Ghost {
        Vec2 pos;
        Vec2 vel;
        Vec2 target;
        double retarget = 0.0;
        bool mimic = false;     // follows real mouse with an offset
        Vec2 mimicOffset;
        double clickFx = 0.0;
    };
    PhantomCursorsCurse() : Curse(CurseId::PhantomCursors) {}
    void activate(CurseContext& ctx) override;
    void update(CurseContext& ctx, double dt) override;
    void renderOverlay(UIManager& ui, const CurseContext& ctx) const override;
    const std::vector<Ghost>& ghosts() const { return ghosts_; }

private:
    std::vector<Ghost> ghosts_;
    Vec2 lastMouse_{};
};

class ShatteredScreenCurse final : public Curse {
public:
    struct Crack {
        std::vector<Vec2> points;
        float width;
    };
    struct Shard {
        Vec2 a, b, c;
        Uint8 alpha;
    };
    ShatteredScreenCurse() : Curse(CurseId::ShatteredScreen) {}
    void activate(CurseContext& ctx) override;
    void update(CurseContext& ctx, double dt) override;
    void onDamage(CurseContext& ctx) override;
    void renderOverlay(UIManager& ui, const CurseContext& ctx) const override;
    size_t impactCount() const { return impacts_.size(); }
    bool bursting() const { return burst_ > 0.0; }

private:
    void addImpact(CurseContext& ctx, Vec2 at, int arms);
    std::vector<Vec2> impacts_;
    std::vector<Crack> cracks_;
    std::vector<Shard> shards_;
    double nextBurst_ = 2.0;
    double burst_ = 0.0;
    std::vector<SDL_FRect> bands_;
    std::uint64_t bandSeed_ = 0;
};

class FlyingDistractionsCurse final : public Curse {
public:
    enum class Kind { Glyph, Eye, Triangle, Square, Ring };
    struct Flyer {
        Kind kind;
        Vec2 pos;
        Vec2 vel;
        float size;
        float minSpeed;
        float maxSpeed;
        float targetSpeed;
        double phaseTimer;   // time until next acceleration change
        double turnTimer;    // time until next unexpected direction change
        float spin;
        float angle;
        char glyph;
        Color color;
        int bounces = 0;
    };
    FlyingDistractionsCurse() : Curse(CurseId::FlyingDistractions) {}
    void activate(CurseContext& ctx) override;
    void update(CurseContext& ctx, double dt) override;
    void renderOverlay(UIManager& ui, const CurseContext& ctx) const override;
    const std::vector<Flyer>& flyers() const { return flyers_; }

private:
    std::vector<Flyer> flyers_;
};

class UnstableInterfaceCurse final : public Curse {
public:
    UnstableInterfaceCurse() : Curse(CurseId::UnstableInterface) {}
    void activate(CurseContext& ctx) override;
    void deactivate(CurseContext& ctx) override;
    void onPhaseChanged(CurseContext& ctx, RoundPhase phase) override;
    void update(CurseContext& ctx, double dt) override;
    void onDamage(CurseContext& ctx) override;
    void renderOverlay(UIManager& ui, const CurseContext& ctx) const override;

    bool isHoverPaused() const { return hoverPause_ && hoverPause_->isRunning(); }
    double hoverPauseRemaining() const { return hoverPause_ ? hoverPause_->remaining() : 0.0; }
    float speedMultiplier() const { return speedMul_; }
    int damageLevel() const { return damage_; }
    Vec2 velocity() const { return vel_; }

private:
    void kick(CurseContext& ctx, float strength);
    std::unique_ptr<Countdown> hoverPause_;
    bool mouseWasInside_ = false;
    bool moving_ = false;
    Vec2 vel_{};
    float baseSpeed_ = 260.f;
    float speedMul_ = 1.f;
    float aggression_ = 1.f;
    double turnTimer_ = 0.5;
    double burstTimer_ = 0.0;
    double nextBurst_ = 1.5;
    double shatterFx_ = 0.0;
    int damage_ = 0;
    std::vector<std::pair<Vec2, Vec2>> cracks_; // box-local coordinates (0..1)
};

class SystemIntrusionCurse final : public Curse {
public:
    explicit SystemIntrusionCurse(double triggerChance) : Curse(CurseId::SystemIntrusion), chance_(triggerChance) {}
    void onRoundStart(CurseContext& ctx) override;
    void update(CurseContext& ctx, double dt) override;
    void renderOverlay(UIManager& ui, const CurseContext& ctx) const override;
    bool armed() const { return armed_ && !fired_; }
    // Test / debug hook: guarantee a hack at the given memorization fraction.
    void forceArm(double atFraction) { armed_ = true; fired_ = false; triggerAt_ = atFraction; }

private:
    double chance_;
    bool armed_ = false;
    bool fired_ = false;
    double triggerAt_ = 0.4;
    double blink_ = 0.0;
};

} // namespace nm
