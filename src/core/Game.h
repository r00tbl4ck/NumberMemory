#pragma once
#include "audio/AudioManager.h"
#include "core/Config.h"
#include "core/InputManager.h"
#include "core/Random.h"
#include "core/StateMachine.h"
#include "core/TimerManager.h"
#include "gfx/SdlHandles.h"
#include "gfx/UIManager.h"
#include "save/SaveManager.h"
#include <filesystem>
#include <memory>
#include <string>

namespace nm {

struct GameOptions {
    std::filesystem::path assetDir;  // empty = <exe dir>/assets
    std::filesystem::path saveDir;   // empty = SDL pref path
    bool headless = false;           // offscreen, no vsync (tests)
    bool audio = true;
    std::uint64_t seed = 0;          // 0 = random
    TimeSource* externalTime = nullptr; // tests inject a manual clock
    int renderInterval = 1;          // tests render every Nth frame (and on screenshots)
};

// Whole-screen post processing requested by states for the current frame.
struct PostFx {
    float shake = 0.f;     // pixels
    float rgbSplit = 0.f;  // pixels
    float glitch = 0.f;    // 0..1, horizontal slice displacement
    float redFlash = 0.f;  // 0..1
    void reset() { *this = PostFx{}; }
};

class Game {
public:
    explicit Game(GameOptions options);
    ~Game();
    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

    bool init();
    int run();
    void frame();
    void dispatchEvent(SDL_Event& e);
    void requestQuit() { running_ = false; }
    bool running() const { return running_; }
    const std::string& error() const { return error_; }

    UIManager& ui() { return *ui_; }
    AudioManager& audio() { return *audio_; }
    SaveManager& save() { return *save_; }
    TimerManager& timers() { return *timers_; }
    InputManager& input() { return input_; }
    StateMachine& states() { return states_; }
    const GameConfig& config() const { return config_; }
    Rng& rng() { return rng_; }
    const TimeSource& time() const { return *time_; }
    PostFx& postFx() { return postFx_; }
    SDL_Window* window() const { return window_.get(); }
    double fps() const { return fps_; }
    std::uint64_t frameCount() const { return frames_; }

    // Applies volumes / fullscreen from the save data.
    void applySettings();
    void persist(); // saves, logging errors
    void requestScreenshot(const std::filesystem::path& p) { screenshotPath_ = p; }

private:
    void renderFrame();
    void composite();

    GameOptions options_;
    std::unique_ptr<TimeSource> ownedTime_;
    TimeSource* time_ = nullptr;
    WindowPtr window_;
    RendererPtr renderer_;
    TexturePtr scene_;
    std::unique_ptr<UIManager> ui_;
    std::unique_ptr<AudioManager> audio_;
    std::unique_ptr<SaveManager> save_;
    std::unique_ptr<TimerManager> timers_;
    InputManager input_;
    StateMachine states_;
    GameConfig config_;
    Rng rng_;
    PostFx postFx_;
    double lastTime_ = 0.0;
    double transition_ = 0.0;
    double fps_ = 0.0;
    double fpsAccum_ = 0.0;
    int fpsFrames_ = 0;
    std::uint64_t frames_ = 0;
    bool running_ = false;
    bool sdlInit_ = false;
    std::string error_;
    std::filesystem::path screenshotPath_;
};

} // namespace nm
