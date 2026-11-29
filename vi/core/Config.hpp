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
    bool wantedFrozen = false;
    int healthValue = 200;
    bool infiniteAmmo = false;
    int weaponIndex = 0;
    int weaponQuantity = 1;
    int weaponAmmo = 500;
    bool teleportVehicle = true;
    int vehiclePresetIndex = 0;
    int vehicleRecipe = 0;
    int vehicleExtra = 0;
    bool vehicleExtraEnabled = true;
    float vehicleDirt = 0.0f;
    int clockHour = 12;
    int clockMinute = 0;
    int clockSecond = 0;
    bool clockPaused = false;
    bool allowUnknownProfile = false;
    bool stackTrace = true;
    std::string lastPage = "session";
};

std::string ConfigPath();
std::string LogPath();
Config Load();
bool Save(const Config& config);

} // namespace xmv
