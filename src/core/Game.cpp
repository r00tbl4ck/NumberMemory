#include "core/Game.h"
#include "states/MainMenuState.h"
#include <SDL3_ttf/SDL_ttf.h>

namespace fs = std::filesystem;

namespace nm {

Game::Game(GameOptions options) : options_(std::move(options)), rng_(options_.seed ? options_.seed : std::random_device{}()) {}

Game::~Game() {
    // Destroy states (and their timers) before the systems they reference.
    states_.clear();
    if (save_) persist();
    timers_.reset();
    audio_.reset();
    ui_.reset();
    scene_.reset();
    renderer_.reset();
    window_.reset();
    if (TTF_WasInit()) TTF_Quit();
    if (sdlInit_) SDL_Quit();
}

bool Game::init() {
    if (options_.headless) SDL_SetHint(SDL_HINT_RENDER_DRIVER, "software");
    SDL_SetAppMetadata("Number Memory", "0.1.0", "com.numbermemory.game");
    SDL_InitFlags flags = SDL_INIT_VIDEO;
    if (options_.audio) flags |= SDL_INIT_AUDIO;
    if (!SDL_Init(flags)) {
        error_ = std::string("SDL_Init failed: ") + SDL_GetError();
        return false;
    }
    sdlInit_ = true;

    if (options_.externalTime) {
        time_ = options_.externalTime;
    } else {
        ownedTime_ = std::make_unique<PerformanceTimeSource>();
        time_ = ownedTime_.get();
    }
    timers_ = std::make_unique<TimerManager>(*time_);

    if (options_.assetDir.empty()) {
        const char* base = SDL_GetBasePath();
        options_.assetDir = fs::path(base ? base : ".") / "assets";
    }
    std::string cfgError;
    config_ = GameConfig::load(options_.assetDir / "config" / "game_config.json", &cfgError);
    if (!cfgError.empty()) SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "%s", cfgError.c_str());

    save_ = std::make_unique<SaveManager>(options_.saveDir.empty() ? SaveManager::defaultDirectory() : options_.saveDir);
    if (!save_->load()) SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "Save data reset: %s", save_->lastError().c_str());

    SDL_WindowFlags wflags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if (options_.headless) wflags = SDL_WINDOW_HIDDEN;
    window_.reset(SDL_CreateWindow("Number Memory", kLogicalWidth, kLogicalHeight, wflags));
    if (!window_) {
        error_ = std::string("SDL_CreateWindow failed: ") + SDL_GetError();
        return false;
    }
    SDL_SetWindowMinimumSize(window_.get(), 960, 540);
    renderer_.reset(SDL_CreateRenderer(window_.get(), nullptr));
    if (!renderer_) {
        error_ = std::string("SDL_CreateRenderer failed: ") + SDL_GetError();
        return false;
    }
    SDL_SetRenderVSync(renderer_.get(), options_.headless ? 0 : 1);
    SDL_SetRenderLogicalPresentation(renderer_.get(), kLogicalWidth, kLogicalHeight, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    scene_.reset(SDL_CreateTexture(renderer_.get(), SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, kLogicalWidth, kLogicalHeight));
    if (!scene_) {
        error_ = std::string("Failed to create scene target: ") + SDL_GetError();
        return false;
    }
    SDL_SetTextureScaleMode(scene_.get(), SDL_SCALEMODE_LINEAR);

    ui_ = std::make_unique<UIManager>(renderer_.get(), options_.assetDir / "fonts");
    if (!ui_->ok()) {
        error_ = ui_->error();
        return false;
    }
    audio_ = std::make_unique<AudioManager>();
    applySettings();
    SDL_StartTextInput(window_.get());

    states_.push(std::make_unique<MainMenuState>(*this));
    states_.applyPending();
    lastTime_ = time_->now();
    running_ = true;
    return true;
}

void Game::applySettings() {
    const auto& s = save_->data().settings;
    if (audio_) {
        audio_->setMasterVolume(s.masterVolume);
        audio_->setSfxVolume(s.sfxVolume);
        audio_->setAmbienceVolume(s.ambienceVolume);
    }
    if (window_ && !options_.headless) SDL_SetWindowFullscreen(window_.get(), s.fullscreen);
}

void Game::persist() {
    if (!save_->save()) SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Save failed: %s", save_->lastError().c_str());
}

void Game::dispatchEvent(SDL_Event& e) {
    if (renderer_) SDL_ConvertEventToRenderCoordinates(renderer_.get(), &e);
    if (e.type == SDL_EVENT_QUIT) {
        running_ = false;
        return;
    }
    if (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_F11 && !e.key.repeat) {
        auto& s = save_->data().settings;
        s.fullscreen = !s.fullscreen;
        applySettings();
        persist();
    }
    input_.handleEvent(e);
    states_.handleEvent(e);
    if (states_.applyPending()) transition_ = 1.0;
}

void Game::frame() {
    const double now = time_->now();
    const double dt = std::clamp(now - lastTime_, 0.0, 0.1);
    lastTime_ = now;
    fpsAccum_ += dt;
    if (++fpsFrames_ >= 30 && fpsAccum_ > 0.0) {
        fps_ = fpsFrames_ / fpsAccum_;
        fpsFrames_ = 0;
        fpsAccum_ = 0.0;
    }

    input_.beginFrame();
    ui_->beginFrame();
    SDL_Event e;
    while (SDL_PollEvent(&e)) dispatchEvent(e);

    postFx_.reset();
    states_.update(dt);
    if (states_.applyPending()) transition_ = 1.0;
    if (states_.empty()) running_ = false;
    transition_ = std::max(0.0, transition_ - dt * 4.0);
    audio_->update();

    if (options_.renderInterval <= 1 || frames_ % static_cast<std::uint64_t>(options_.renderInterval) == 0 ||
        !screenshotPath_.empty())
        renderFrame();
    ++frames_;
}

void Game::renderFrame() {
    SDL_Renderer* r = renderer_.get();
    SDL_SetRenderTarget(r, scene_.get());
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, palette::Black.r, palette::Black.g, palette::Black.b, 255);
    SDL_RenderClear(r);
    states_.render();
    if (transition_ > 0.0) ui_->fillRect({0, 0, kLogicalWidth, kLogicalHeight}, Color{0, 0, 0, static_cast<Uint8>(transition_ * 255)});
    SDL_SetRenderTarget(r, nullptr);
    composite();
    if (!screenshotPath_.empty()) {
        if (SDL_Surface* s = SDL_RenderReadPixels(r, nullptr)) {
            SDL_SaveBMP(s, screenshotPath_.string().c_str());
            SDL_DestroySurface(s);
        }
        screenshotPath_.clear();
    }
    SDL_RenderPresent(r);
}

void Game::composite() {
    SDL_Renderer* r = renderer_.get();
    SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
    SDL_RenderClear(r);
    const auto& s = save_->data().settings;
    const float intensity = std::clamp(s.effectsIntensity, 0.f, 1.5f);
    const float shake = s.screenShake ? postFx_.shake * intensity : 0.f;
    SDL_FRect dst{0, 0, kLogicalWidth, kLogicalHeight};
    if (shake > 0.f) {
        dst.x += rng_.realf(-shake, shake);
        dst.y += rng_.realf(-shake, shake);
    }
    SDL_Texture* scene = scene_.get();
    SDL_SetTextureBlendMode(scene, SDL_BLENDMODE_NONE);
    SDL_SetTextureColorMod(scene, 255, 255, 255);
    SDL_SetTextureAlphaMod(scene, 255);
    SDL_RenderTexture(r, scene, nullptr, &dst);

    const float split = postFx_.rgbSplit * intensity;
    if (split > 0.3f) {
        SDL_SetTextureBlendMode(scene, SDL_BLENDMODE_ADD);
        SDL_SetTextureAlphaMod(scene, 90);
        SDL_SetTextureColorMod(scene, 255, 0, 0);
        SDL_FRect d1 = dst;
        d1.x -= split;
        SDL_RenderTexture(r, scene, nullptr, &d1);
        SDL_SetTextureColorMod(scene, 0, 120, 255);
        SDL_FRect d2 = dst;
        d2.x += split;
        SDL_RenderTexture(r, scene, nullptr, &d2);
    }
    const float glitch = postFx_.glitch * intensity;
    if (glitch > 0.01f) {
        SDL_SetTextureBlendMode(scene, SDL_BLENDMODE_NONE);
        SDL_SetTextureColorMod(scene, 255, 255, 255);
        SDL_SetTextureAlphaMod(scene, 255);
        const int slices = 1 + static_cast<int>(glitch * 8);
        for (int i = 0; i < slices; ++i) {
            const float h = rng_.realf(3.f, 28.f);
            const float y = rng_.realf(0.f, kLogicalHeight - h);
            const float off = rng_.realf(-40.f, 40.f) * glitch;
            SDL_FRect src{0, y, kLogicalWidth, h};
            SDL_FRect d{dst.x + off, dst.y + y, kLogicalWidth, h};
            SDL_RenderTexture(r, scene, &src, &d);
        }
    }
    SDL_SetTextureBlendMode(scene, SDL_BLENDMODE_NONE);
    SDL_SetTextureColorMod(scene, 255, 255, 255);
    SDL_SetTextureAlphaMod(scene, 255);
    if (postFx_.redFlash > 0.f) {
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r, 200, 0, 20, static_cast<Uint8>(std::clamp(postFx_.redFlash, 0.f, 1.f) * 120));
        SDL_FRect full{0, 0, kLogicalWidth, kLogicalHeight};
        SDL_RenderFillRect(r, &full);
    }
}

int Game::run() {
    while (running_) {
        const double start = time_->now();
        frame();
        // Safety cap in case vsync is unavailable (~240 fps).
        const double spent = time_->now() - start;
        if (spent < 1.0 / 240.0) SDL_DelayPrecise(static_cast<Uint64>((1.0 / 240.0 - spent) * 1e9));
    }
    states_.clear();
    persist();
    return 0;
}

} // namespace nm
