#include "audio/AudioManager.h"
#include <cmath>
#include <numbers>
#include <random>

namespace nm {

namespace {
constexpr float kTwoPi = 2.f * std::numbers::pi_v<float>;

struct Synth {
    int rate;
    std::vector<float> out;
    std::mt19937 rng{1234};

    explicit Synth(int r) : rate(r) {}
    void ensureSamples(size_t n) {
        if (out.size() < n) out.resize(n, 0.f);
    }
    // Adds a tone with linear frequency sweep and exponential decay.
    void tone(float start, float dur, float f0, float f1, float amp, int wave = 0, float decay = 6.f) {
        const size_t s0 = static_cast<size_t>(start * rate);
        const size_t n = static_cast<size_t>(dur * rate);
        ensureSamples(s0 + n);
        float phase = 0.f;
        for (size_t i = 0; i < n; ++i) {
            const float t = static_cast<float>(i) / rate;
            const float k = static_cast<float>(i) / n;
            const float f = f0 + (f1 - f0) * k;
            phase += kTwoPi * f / rate;
            float v = 0.f;
            switch (wave) {
            case 0: v = std::sin(phase); break;                              // sine
            case 1: v = std::sin(phase) > 0 ? 0.6f : -0.6f; break;           // square
            case 2: v = 2.f * (phase / kTwoPi - std::floor(phase / kTwoPi + 0.5f)); break; // saw
            }
            const float attack = std::min(1.f, t * 400.f);
            const float env = attack * std::exp(-decay * t);
            out[s0 + i] += v * amp * env;
        }
    }
    void noise(float start, float dur, float amp, float decay = 10.f) {
        std::uniform_real_distribution<float> d(-1.f, 1.f);
        const size_t s0 = static_cast<size_t>(start * rate);
        const size_t n = static_cast<size_t>(dur * rate);
        ensureSamples(s0 + n);
        float lp = 0.f;
        for (size_t i = 0; i < n; ++i) {
            const float t = static_cast<float>(i) / rate;
            lp += (d(rng) - lp) * 0.5f;
            out[s0 + i] += lp * amp * std::exp(-decay * t);
        }
    }
    void bitcrush(int steps) {
        for (size_t i = 0; i < out.size(); ++i) {
            if (i % static_cast<size_t>(steps) != 0) out[i] = out[i - i % static_cast<size_t>(steps)];
        }
    }
    std::vector<float> take() {
        for (auto& v : out) v = std::tanh(v); // soft clip
        return std::move(out);
    }
};
} // namespace

AudioManager::AudioManager() {
    synthesize();
    SDL_AudioSpec spec{SDL_AUDIO_F32, 1, kRate};
    device_ = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec);
    if (!device_) {
        SDL_LogWarn(SDL_LOG_CATEGORY_AUDIO, "Audio disabled: %s", SDL_GetError());
        return;
    }
    for (auto& v : voices_) {
        v.reset(SDL_CreateAudioStream(&spec, nullptr));
        if (v) SDL_BindAudioStream(device_, v.get());
    }
    ambienceStream_.reset(SDL_CreateAudioStream(&spec, nullptr));
    if (ambienceStream_) SDL_BindAudioStream(device_, ambienceStream_.get());
    SDL_ResumeAudioDevice(device_);
}

AudioManager::~AudioManager() {
    for (auto& v : voices_) v.reset(); // destroying a stream unbinds it
    ambienceStream_.reset();
    if (device_) SDL_CloseAudioDevice(device_);
}

void AudioManager::synthesize() {
    auto make = [&](Sfx s, auto&& fn) {
        Synth sy(kRate);
        fn(sy);
        buffers_[static_cast<size_t>(s)] = sy.take();
    };
    make(Sfx::Click, [](Synth& s) { s.tone(0, 0.06f, 1800, 900, 0.35f, 0, 40); s.noise(0, 0.02f, 0.15f, 120); });
    make(Sfx::Hover, [](Synth& s) { s.tone(0, 0.04f, 2400, 2600, 0.08f, 0, 60); });
    make(Sfx::Key, [](Synth& s) { s.noise(0, 0.03f, 0.25f, 140); s.tone(0, 0.03f, 900, 700, 0.12f, 1, 90); });
    make(Sfx::Tick, [](Synth& s) { s.tone(0, 0.05f, 1000, 1000, 0.25f, 0, 50); });
    make(Sfx::TickFinal, [](Synth& s) { s.tone(0, 0.12f, 1400, 1400, 0.3f, 1, 25); });
    make(Sfx::Correct, [](Synth& s) {
        s.tone(0, 0.12f, 660, 660, 0.3f, 0, 14);
        s.tone(0.08f, 0.2f, 990, 990, 0.3f, 0, 10);
    });
    make(Sfx::Wrong, [](Synth& s) {
        s.tone(0, 0.35f, 220, 110, 0.4f, 2, 6);
        s.tone(0, 0.35f, 233, 116, 0.3f, 2, 6);
    });
    make(Sfx::LevelUp, [](Synth& s) {
        const float notes[] = {523, 659, 784, 1046};
        for (int i = 0; i < 4; ++i) s.tone(i * 0.07f, 0.25f, notes[i], notes[i], 0.22f, 0, 8);
    });
    make(Sfx::HealthLoss, [](Synth& s) {
        s.tone(0, 0.5f, 90, 40, 0.7f, 0, 5);
        s.noise(0, 0.25f, 0.5f, 12);
        s.bitcrush(6);
    });
    make(Sfx::HackAlarm, [](Synth& s) {
        for (int i = 0; i < 2; ++i) s.tone(i * 0.3f, 0.28f, 880, 440, 0.35f, 1, 2);
    });
    make(Sfx::HackSuccess, [](Synth& s) {
        s.tone(0, 0.1f, 440, 880, 0.25f, 1, 10);
        s.tone(0.1f, 0.3f, 880, 1320, 0.25f, 0, 6);
    });
    make(Sfx::Glitch, [](Synth& s) {
        s.noise(0, 0.18f, 0.5f, 18);
        s.tone(0, 0.18f, 3000, 200, 0.2f, 1, 12);
        s.bitcrush(12);
    });
    make(Sfx::CurseUnlock, [](Synth& s) {
        s.tone(0, 1.2f, 55, 52, 0.6f, 2, 2);
        s.tone(0, 1.2f, 82.5f, 78, 0.35f, 2, 2);
        s.noise(0, 0.6f, 0.25f, 4);
    });
    make(Sfx::GameOver, [](Synth& s) {
        s.tone(0, 1.8f, 196, 98, 0.45f, 2, 1.6f);
        s.tone(0.05f, 1.8f, 185, 92, 0.35f, 2, 1.6f);
        s.noise(0, 1.0f, 0.2f, 3);
        s.bitcrush(4);
    });
    // Seamless 4-second drone loop for SchizoMem ambience (whole-cycle frequencies).
    {
        const int n = kRate * 4;
        droneLoop_.resize(static_cast<size_t>(n));
        for (int i = 0; i < n; ++i) {
            const float t = static_cast<float>(i) / kRate;
            const float lfo = 0.5f + 0.5f * std::sin(kTwoPi * 0.25f * t);
            droneLoop_[static_cast<size_t>(i)] =
                0.22f * std::sin(kTwoPi * 55.f * t) + 0.12f * std::sin(kTwoPi * 55.5f * t) * lfo +
                0.06f * std::sin(kTwoPi * 110.25f * t) * (1.f - lfo) + 0.03f * std::sin(kTwoPi * 331.f * t) * lfo;
        }
    }
}

void AudioManager::play(Sfx sfx, float volume, float pitchJitter) {
    if (!device_) return;
    const auto& buf = buffers_[static_cast<size_t>(sfx)];
    if (buf.empty()) return;
    // Prefer an idle voice, otherwise steal round-robin.
    int chosen = -1;
    for (int i = 0; i < kVoices; ++i) {
        const int idx = (nextVoice_ + i) % kVoices;
        if (voices_[static_cast<size_t>(idx)] && SDL_GetAudioStreamQueued(voices_[static_cast<size_t>(idx)].get()) == 0) {
            chosen = idx;
            break;
        }
    }
    if (chosen < 0) chosen = nextVoice_;
    nextVoice_ = (chosen + 1) % kVoices;
    SDL_AudioStream* s = voices_[static_cast<size_t>(chosen)].get();
    if (!s) return;
    SDL_ClearAudioStream(s);
    SDL_SetAudioStreamGain(s, master_ * sfx_ * volume);
    if (pitchJitter > 0.f) {
        static std::mt19937 jr{99};
        std::uniform_real_distribution<float> d(1.f - pitchJitter, 1.f + pitchJitter);
        SDL_SetAudioStreamFrequencyRatio(s, d(jr));
    } else {
        SDL_SetAudioStreamFrequencyRatio(s, 1.f);
    }
    SDL_PutAudioStreamData(s, buf.data(), static_cast<int>(buf.size() * sizeof(float)));
}

void AudioManager::applyAmbienceGain() {
    if (ambienceStream_) SDL_SetAudioStreamGain(ambienceStream_.get(), master_ * ambience_ * ambienceIntensity_);
}

void AudioManager::setAmbience(bool on, float intensity) {
    ambienceIntensity_ = intensity;
    if (on == ambienceOn_) {
        applyAmbienceGain();
        return;
    }
    ambienceOn_ = on;
    if (!ambienceStream_) return;
    if (!on) SDL_ClearAudioStream(ambienceStream_.get());
    applyAmbienceGain();
    update();
}

void AudioManager::update() {
    if (!device_ || !ambienceOn_ || !ambienceStream_) return;
    // Keep roughly one loop queued ahead.
    if (SDL_GetAudioStreamQueued(ambienceStream_.get()) < static_cast<int>(droneLoop_.size() * sizeof(float)))
        SDL_PutAudioStreamData(ambienceStream_.get(), droneLoop_.data(), static_cast<int>(droneLoop_.size() * sizeof(float)));
}

} // namespace nm
