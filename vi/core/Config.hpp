#pragma once

#include <string>

namespace xmv {

struct Config {
    std::string language = "zh";
    int theme = 0;
    std::string hotkey = "M";
    int width = 820;
    int height = 680;
    int x = 0;
    int y = 0;
    bool playerGod = false;
    bool vehicleGod = false;
    int wantedLevel = 0;
    bool teleportVehicle = true;
    bool allowUnknownProfile = false;
    bool stackTrace = true;
    std::string lastPage = "session";
};

std::string ConfigPath();
std::string LogPath();
Config Load();
bool Save(const Config& config);

} // namespace xmv
