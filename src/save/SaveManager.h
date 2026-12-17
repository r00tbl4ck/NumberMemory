#pragma once
#include "save/SaveData.h"
#include <filesystem>
#include <string>

namespace nm {

// Persists SaveData as JSON. Writes are crash safe: data goes to a temporary
// file which is flushed and atomically renamed over the real save, and the
// previous good save is kept as a .bak fallback.
class SaveManager {
public:
    explicit SaveManager(std::filesystem::path directory);

    // Loads save.json, falling back to save.json.bak. A corrupt file is moved
    // aside (save.json.corrupt) instead of being overwritten silently.
    bool load();
    bool save();

    SaveData& data() { return data_; }
    const SaveData& data() const { return data_; }

    const std::filesystem::path& savePath() const { return path_; }
    const std::string& lastError() const { return lastError_; }

    // Returns the platform user-data directory (SDL_GetPrefPath).
    static std::filesystem::path defaultDirectory();

private:
    bool tryLoad(const std::filesystem::path& p);

    std::filesystem::path dir_;
    std::filesystem::path path_;
    SaveData data_;
    std::string lastError_;
};

} // namespace nm
