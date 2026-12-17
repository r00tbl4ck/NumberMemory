#include "save/SaveManager.h"
#include <SDL3/SDL.h>
#include <fstream>
#include <nlohmann/json.hpp>

namespace fs = std::filesystem;

namespace nm {

SaveManager::SaveManager(fs::path directory) : dir_(std::move(directory)), path_(dir_ / "save.json") {}

fs::path SaveManager::defaultDirectory() {
    char* pref = SDL_GetPrefPath("NumberMemory", "NumberMemory");
    if (!pref) return fs::current_path() / "userdata";
    fs::path p = fs::path(reinterpret_cast<const char8_t*>(pref));
    SDL_free(pref);
    return p;
}

bool SaveManager::tryLoad(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    if (!in) return false;
    try {
        const auto j = nlohmann::json::parse(in);
        data_ = j.get<SaveData>();
        return true;
    } catch (const std::exception& e) {
        lastError_ = "failed to parse " + p.string() + ": " + e.what();
        return false;
    }
}

bool SaveManager::load() {
    std::error_code ec;
    if (!fs::exists(path_, ec) && !fs::exists(fs::path(path_).concat(".bak"), ec)) {
        data_ = SaveData{};
        return true; // fresh install
    }
    if (tryLoad(path_)) return true;
    if (fs::exists(path_, ec)) fs::rename(path_, fs::path(path_).concat(".corrupt"), ec);
    if (tryLoad(fs::path(path_).concat(".bak"))) return true;
    data_ = SaveData{};
    return false;
}

bool SaveManager::save() {
    std::error_code ec;
    fs::create_directories(dir_, ec);
    const fs::path tmp = fs::path(path_).concat(".tmp");
    const fs::path bak = fs::path(path_).concat(".bak");
    try {
        nlohmann::json j = data_;
        const std::string text = j.dump(2);
        {
            std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
            if (!out) {
                lastError_ = "cannot open " + tmp.string();
                return false;
            }
            out.write(text.data(), static_cast<std::streamsize>(text.size()));
            out.flush();
            if (!out) {
                lastError_ = "write failed for " + tmp.string();
                return false;
            }
        }
        // Keep the last known-good save as a backup before replacing it.
        if (fs::exists(path_, ec)) fs::copy_file(path_, bak, fs::copy_options::overwrite_existing, ec);
        fs::rename(tmp, path_, ec);
        if (ec) {
            lastError_ = "rename failed: " + ec.message();
            return false;
        }
        return true;
    } catch (const std::exception& e) {
        lastError_ = e.what();
        return false;
    }
}

} // namespace nm
