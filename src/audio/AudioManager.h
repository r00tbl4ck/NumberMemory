#pragma once
#include "gfx/SdlHandles.h"
#include <array>
#include <vector>

namespace nm {

enum class Sfx {
    Click,
    Hover,
    Key,
    Tick,
    TickFinal,
    Correct,
    Wrong,
    LevelUp,
    HealthLoss,
    HackAlarm,
    HackSuccess,
    Glitch,
    CurseUnlock,
    GameOver,
    Count
};

// All sounds are synthesised procedurally at start-up, so the game ships with
// no third-party audio assets. Several SDL audio streams bound to one device
// act as mixer voices; SDL mixes them.
class AudioManager {
public:
    AudioManager();
    ~AudioManager();
    AudioManager(const AudioManager&) = delete;
    AudioManager& operator=(const AudioManager&) = delete;

    bool ok() const { return device_ != 0; }

    void play(Sfx sfx, float volume = 1.f, float pitchJitter = 0.f);
    void setMasterVolume(float v) { master_ = v; applyAmbienceGain(); }
    void setSfxVolume(float v) { sfx_ = v; }
    void setAmbienceVolume(float v) { ambience_ = v; applyAmbienceGain(); }
    // Low drone used by SchizoMem. Intensity 0 stops it.
    void setAmbience(bool on, float intensity = 1.f);
    void update(); // feeds the ambience stream

private:
    static constexpr int kRate = 44100;
    static constexpr int kVoices = 12;
    void synthesize();
    void applyAmbienceGain();

    SDL_AudioDeviceID device_ = 0;
    std::array<AudioStreamPtr, kVoices> voices_{};
    AudioStreamPtr ambienceStream_;
    std::array<std::vector<float>, static_cast<size_t>(Sfx::Count)> buffers_{};
    std::vector<float> droneLoop_;
    int nextVoice_ = 0;
    float master_ = 0.8f;
    float sfx_ = 0.8f;
    float ambience_ = 0.5f;
    bool ambienceOn_ = false;
    float ambienceIntensity_ = 1.f;
};

} // namespace nm
