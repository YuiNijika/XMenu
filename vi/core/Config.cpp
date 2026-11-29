#include "core/Config.hpp"

#include <XBase/Json.h>
#include <XBase/Log.h>
#include <XBase/Platform.h>

#include <algorithm>

namespace xmv {
namespace {

constexpr const char* kSchema = "xmenu.vi.config";
constexpr int kSchemaVersion = 1;

} // namespace

std::string ConfigPath() {
    return XBase::Platform::ModDirectory("XMenu") + "vi.config.json";
}

std::string LogPath() {
    return XBase::Platform::ModLogPath("XMenu");
}

Config Load() {
    Config config;
    const std::string path = ConfigPath();
    if (!XBase::Platform::FileExists(path)) return config;

    const XBase::Json::Value root = XBase::Json::Value::Load(path);
    if (!root.IsObject()) {
        XBase::Log::Warn("VI: 菜单配置不是 JSON 对象，已使用默认配置");
        return config;
    }
    if (root["schema"].AsString() != kSchema) {
        XBase::Log::Warn("VI: 菜单配置 schema 不匹配，已使用默认配置");
        return config;
    }

    const XBase::Json::Value& general = root["general"];
    config.language = general["language"].AsString(config.language);
    config.theme = general["theme"].AsInt(config.theme);
    config.hotkey = general["hotkey"].AsString(config.hotkey);
    config.allowUnknownProfile =
        general["allowUnknownProfile"].AsBool(config.allowUnknownProfile);
    config.stackTrace = general["stackTrace"].AsBool(config.stackTrace);
    config.lastPage = general["lastPage"].AsString(config.lastPage);

    const XBase::Json::Value& window = root["window"];
    config.width = window["width"].AsInt(config.width);
    config.height = window["height"].AsInt(config.height);
    config.x = window["x"].AsInt(config.x);
    config.y = window["y"].AsInt(config.y);

    const XBase::Json::Value& player = root["player"];
    config.playerGod = player["godMode"].AsBool(config.playerGod);
    config.wantedLevel = player["wantedLevel"].AsInt(config.wantedLevel);
    config.wantedFrozen = player["wantedFrozen"].AsBool(config.wantedFrozen);
    config.healthValue = player["healthValue"].AsInt(config.healthValue);
    config.infiniteAmmo = player["infiniteAmmo"].AsBool(config.infiniteAmmo);
    config.weaponIndex = player["weaponIndex"].AsInt(config.weaponIndex);
    config.weaponQuantity = player["weaponQuantity"].AsInt(config.weaponQuantity);
    config.weaponAmmo = player["weaponAmmo"].AsInt(config.weaponAmmo);
    config.teleportVehicle = player["teleportVehicle"].AsBool(config.teleportVehicle);

    const XBase::Json::Value& vehicle = root["vehicle"];
    config.vehicleGod = vehicle["godMode"].AsBool(config.vehicleGod);
    config.vehiclePresetIndex = vehicle["presetIndex"].AsInt(config.vehiclePresetIndex);
    config.vehicleRecipe = vehicle["recipe"].AsInt(config.vehicleRecipe);
    config.vehicleExtra = vehicle["extra"].AsInt(config.vehicleExtra);
    config.vehicleExtraEnabled = vehicle["extraEnabled"].AsBool(config.vehicleExtraEnabled);
    config.vehicleDirt = static_cast<float>(
        vehicle["dirt"].AsNumber(config.vehicleDirt));

    const XBase::Json::Value& world = root["world"];
    config.clockHour = world["hour"].AsInt(config.clockHour);
    config.clockMinute = world["minute"].AsInt(config.clockMinute);
    config.clockSecond = world["second"].AsInt(config.clockSecond);
    config.clockPaused = world["paused"].AsBool(config.clockPaused);

    config.language = config.language == "en" ? "en" : "zh";
    config.theme = std::clamp(config.theme, 0, 1);
    config.width = std::clamp(config.width, 640, 1920);
    config.height = std::clamp(config.height, 480, 1440);
    config.wantedLevel = std::clamp(config.wantedLevel, 0, 6);
    config.healthValue = std::clamp(config.healthValue, 1, 1000);
    config.weaponIndex = (std::max)(0, config.weaponIndex);
    config.weaponQuantity = std::clamp(config.weaponQuantity, 1, 1000);
    config.weaponAmmo = std::clamp(config.weaponAmmo, 0, 100000);
    config.vehiclePresetIndex = (std::max)(0, config.vehiclePresetIndex);
    config.vehicleExtra = std::clamp(config.vehicleExtra, 0, 31);
    config.vehicleDirt = std::clamp(config.vehicleDirt, 0.0f, 1.0f);
    config.clockHour = std::clamp(config.clockHour, 0, 23);
    config.clockMinute = std::clamp(config.clockMinute, 0, 59);
    config.clockSecond = std::clamp(config.clockSecond, 0, 59);
    if (config.hotkey.empty()) config.hotkey = "M";
    return config;
}

bool Save(const Config& config) {
    XBase::Json::Value root;
    root.Set("schema", kSchema);
    root.Set("schemaVersion", kSchemaVersion);

    XBase::Json::Value general;
    general.Set("language", config.language);
    general.Set("theme", config.theme);
    general.Set("hotkey", config.hotkey);
    general.Set("allowUnknownProfile", config.allowUnknownProfile);
    general.Set("stackTrace", config.stackTrace);
    general.Set("lastPage", config.lastPage);
    root.Set("general", general);

    XBase::Json::Value window;
    window.Set("width", config.width);
    window.Set("height", config.height);
    window.Set("x", config.x);
    window.Set("y", config.y);
    root.Set("window", window);

    XBase::Json::Value player;
    player.Set("godMode", config.playerGod);
    player.Set("wantedLevel", config.wantedLevel);
    player.Set("wantedFrozen", config.wantedFrozen);
    player.Set("healthValue", config.healthValue);
    player.Set("infiniteAmmo", config.infiniteAmmo);
    player.Set("weaponIndex", config.weaponIndex);
    player.Set("weaponQuantity", config.weaponQuantity);
    player.Set("weaponAmmo", config.weaponAmmo);
    player.Set("teleportVehicle", config.teleportVehicle);
    root.Set("player", player);

    XBase::Json::Value vehicle;
    vehicle.Set("godMode", config.vehicleGod);
    vehicle.Set("presetIndex", config.vehiclePresetIndex);
    vehicle.Set("recipe", config.vehicleRecipe);
    vehicle.Set("extra", config.vehicleExtra);
    vehicle.Set("extraEnabled", config.vehicleExtraEnabled);
    vehicle.Set("dirt", config.vehicleDirt);
    root.Set("vehicle", vehicle);

    XBase::Json::Value world;
    world.Set("hour", config.clockHour);
    world.Set("minute", config.clockMinute);
    world.Set("second", config.clockSecond);
    world.Set("paused", config.clockPaused);
    root.Set("world", world);

    XBase::Platform::EnsureDirectory(XBase::Platform::ModDirectory("XMenu"));
    return XBase::Json::Value::Save(root, ConfigPath());
}

} // namespace xmv
