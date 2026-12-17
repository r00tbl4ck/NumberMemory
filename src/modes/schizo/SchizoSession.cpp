#include "modes/schizo/SchizoSession.h"
#include <algorithm>

namespace nm {

SchizoSession::SchizoSession(const GameConfig& cfg, Rng& rng, const TimeSource& time)
    : cfg_(cfg), rng_(rng), progression_(cfg), curses_(cfg), context_(rng, time) {
    context_.answer = &answer_;
}

SchizoSession::~SchizoSession() { curses_.clear(context_); }

void SchizoSession::startRun(const std::vector<CurseId>& manualCurses, bool hardcore) {
    curses_.clear(context_);
    answer_.clear();
    rewards_.reset();
    hardcore_ = hardcore;
    maxHealth_ = hardcore ? 1 : cfg_.schizo.startHealth;
    health_ = maxHealth_;
    successes_ = streak_ = bestStreak_ = hackDefenses_ = hacksFailed_ = 0;
    gameOver_ = false;
    context_.sequence.clear();
    context_.previousSequence.clear();
    context_.level = 1;
    context_.phase = RoundPhase::Intro;
    context_.inputBox = context_.inputBoxHome;
    manual_.clear();
    // Manually selected curses are active from level 1 for the whole run.
    for (CurseId id : manualCurses) {
        if (curses_.activate(id, CurseSource::Manual, 0, true, context_)) manual_.push_back(id);
    }
}

void SchizoSession::endRun() {
    curses_.clear(context_);
    answer_.clear();
}

void SchizoSession::beginRound() {
    SequenceSpec spec;
    spec.length = progression_.baseLength(successes_);
    curses_.modifySpec(spec);
    context_.previousSequence = context_.sequence;
    context_.sequence = SequenceGenerator::generate(spec, rng_);
    context_.level = level();
    const int len = static_cast<int>(context_.sequence.size());
    memorizeTime_ = progression_.memorizeTime(len, level(), hackDefenses_);
    answer_.clear();
    curses_.onRoundStart(context_);
}

std::string SchizoSession::expectedAnswer() const {
    std::string e = context_.sequence;
    if (curses_.reversesAnswer()) std::reverse(e.begin(), e.end());
    return e;
}

double SchizoSession::hackTimePenalty() const { return cfg_.schizo.hackDefensePenalty * hackDefenses_; }

void SchizoSession::typeChar(char c) {
    answer_.setMasked(curses_.masksInput());
    answer_.insert(curses_.transformInput(c));
}

void SchizoSession::typeBackspace() {
    answer_.setBackspaceAllowed(!curses_.blocksBackspace());
    answer_.backspace();
}

void SchizoSession::takeDamage() {
    health_ = std::max(0, health_ - 1);
    streak_ = 0;
    curses_.onDamage(context_);
    if (hardcore_ || health_ <= 0) gameOver_ = true;
}

SchizoRoundResult SchizoSession::submit(const std::string& given) {
    SchizoRoundResult r;
    r.expected = expectedAnswer();
    r.given = given;
    r.correct = answersMatch(r.expected, given, caseSensitive());
    if (!r.correct) {
        takeDamage();
        r.gameOver = gameOver_;
        return r;
    }
    const int oldBase = progression_.baseLength(successes_);
    ++successes_;
    ++streak_;
    bestStreak_ = std::max(bestStreak_, streak_);
    r.lengthIncreased = progression_.baseLength(successes_) > oldBase;

    r.expiredCurses = curses_.advanceLevel(context_);
    if (progression_.curseUnlockDue(successes_)) {
        if (auto id = progression_.pickRandomCurse(rng_, curses_, r.expiredCurses)) {
            const bool permanent = progression_.permanentEligible(successes_) && rng_.chance(cfg_.schizo.permanentChance);
            if (curses_.activate(*id, CurseSource::Random, cfg_.schizo.curseDuration, permanent, context_)) {
                r.unlockedCurse = id;
                r.unlockedPermanent = permanent;
            }
        }
    }
    context_.level = level();
    return r;
}

HackResolution SchizoSession::resolveHack(bool success) {
    HackResolution h;
    h.success = success;
    if (success) {
        ++hackDefenses_; // future memorization times shrink by the configured penalty
        rewards_.grantOpportunity();
        h.rewardEarned = true;
    } else {
        ++hacksFailed_;
        takeDamage();
    }
    h.gameOver = gameOver_;
    return h;
}

} // namespace nm
