#include "XMenuPluginHost.h"

#include <XBase/Abi.h>
#include <XBase/Capabilities.h>
#include <XBase/Hooks.h>
#include <XBase/Host.h>
#include <XBase/Input.h>
#include <XBase/Json.h>
#include <XBase/Platform.h>
#include <XBase/Player.h>
#include <XBase/Runtime.h>
#include <XBase/Teleport.h>
#include <XBase/UI.h>
#include <XBase/Vehicle.h>
#include <XBase/World.h>

#include "integration/XBaseBridge.h"
#include "ui/MenuState.h"
#include "utils/Log.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>

#define NOMINMAX
#include <windows.h>

namespace XBase::Host {
// Host.cpp 内置的延迟提示队列，只应由宿主 process 事件刷新
void FlushPendingMessage();
}

namespace {

const XBaseRuntime* g_runtime = nullptr;
std::uintptr_t g_runtimeModule = 0;
bool g_installed = false;
bool g_pluginsWantRender = false;
bool g_panelVisible = false;
std::uint64_t g_pluginsPollAt = 0;
void (*g_modGameInit)(void*) = nullptr;
void (*g_modProcess)(void*) = nullptr;
void* g_modUserData = nullptr;

std::wstring ModuleName() {
    const char* game = XBase::Runtime::GetGameKey();
    if (game && std::strcmp(game, "sa") == 0) return L"XBaseSA.dll";
    if (game && std::strcmp(game, "iii") == 0) return L"XBaseIII.dll";
    return L"XBaseVC.dll";
}

XBase::Json::Value Object() {
    XBase::Json::Value value;
    value.type = XBase::Json::Value::Object;
    value.data = std::unordered_map<std::string, XBase::Json::Value>();
    return value;
}

XBase::Color UnpackColor(std::uint32_t packed) {
    return XBase::Color{
        static_cast<std::uint8_t>((packed >> 16) & 0xFFu),
        static_cast<std::uint8_t>((packed >> 8) & 0xFFu),
        static_cast<std::uint8_t>(packed & 0xFFu),
        static_cast<std::uint8_t>((packed >> 24) & 0xFFu),
    };
}

bool RequireFeature(XBase::FeatureCapability capability, std::string& error) {
    if (XBase::HasCapability(capability)) return true;
    error = "Unsupported: capability is not available on this game/backend";
    return false;
}

int CopyText(const std::string& value, char* buffer, std::uint32_t capacity) {
    const std::size_t needed = value.size() + 1;
    if (buffer && capacity >= needed) std::memcpy(buffer, value.c_str(), needed);
    return static_cast<int>(needed);
}

const XBaseRuntime* LoadRuntime() {
    // 单文件前置已经把唯一共享运行时注入为 XBase.dll；优先复用它，
    // 否则加载 XBaseVC.dll 会建立第二份 Hooks/Input/Core 状态，热键和渲染回调会分裂。
    HMODULE module = GetModuleHandleW(L"XBase.dll");
    std::wstring name;
    if (!module) {
        name = ModuleName();
        module = GetModuleHandleW(name.c_str());
    }
    if (!module) {
        if (name.empty()) name = ModuleName();
        const std::wstring path = XBase::Platform::Utf8ToWide(
            XBase::Platform::GameDirectory() + "\\XBase\\Library\\"
            + XBase::Platform::WideToUtf8(name));
        module = LoadLibraryW(path.c_str());
    }
    if (!module) return nullptr;

    const auto getRuntime = reinterpret_cast<XBaseGetRuntimeFn>(
        GetProcAddress(module, XBASE_GET_RUNTIME_NAME));
    if (!getRuntime) return nullptr;
    g_runtimeModule = reinterpret_cast<std::uintptr_t>(module);
    return getRuntime(XBASE_ABI_VERSION);
}

int PanelMount(const char* specJson, void*) {
    if (!g_runtime || !g_runtime->panelMount || !specJson) return 0;
    return g_runtime->panelMount(specJson);
}

void PanelUnmount(const char* modId, void*) {
    if (g_runtime && g_runtime->panelUnmount && modId) g_runtime->panelUnmount(modId);
}

int PanelBindValue(
    const char* controlId,
    double (*read)(void*),
    void (*write)(double, void*),
    void* callbackUserData,
    void*) {
    if (!g_runtime || !g_runtime->panelBindValue || !controlId) return 0;
    return g_runtime->panelBindValue(controlId, read, write, callbackUserData);
}

int PanelBindText(
    const char* controlId,
    int (*read)(char*, std::uint32_t, void*),
    void (*write)(const char*, void*),
    void* callbackUserData,
    void*) {
    if (!g_runtime || !g_runtime->panelBindText || !controlId) return 0;
    return g_runtime->panelBindText(controlId, read, write, callbackUserData);
}

int PanelBindAction(
    const char* controlId,
    void (*run)(void*),
    void* callbackUserData,
    void*) {
    if (!g_runtime || !g_runtime->panelBindAction || !controlId) return 0;
    return g_runtime->panelBindAction(controlId, run, callbackUserData);
}

void PanelNotifyChanged(const char* controlId, double value, void*) {
    if (g_runtime && g_runtime->panelNotifyChanged && controlId) {
        g_runtime->panelNotifyChanged(controlId, value);
    }
}

void PanelNotifyTextChanged(const char* controlId, const char* value, void*) {
    if (g_runtime && g_runtime->panelNotifyTextChanged && controlId) {
        g_runtime->panelNotifyTextChanged(controlId, value ? value : "");
    }
}

int PanelAvailable(void*) {
    return g_runtime && g_runtime->panelAvailable ? g_runtime->panelAvailable() : 0;
}

void PanelShow(const char* modId, void*) {
    if (g_runtime && g_runtime->panelShow) g_runtime->panelShow(modId ? modId : "");
}

void PanelHide(void*) {
    if (g_runtime && g_runtime->panelHide) g_runtime->panelHide();
}

int GameSnapshot(char* buffer, std::uint32_t capacity, void*) {
    XBase::Json::Value root = Object();
    const bool ready = XBaseBridge::IsWorldReady();
    root.Set("worldReady", XBase::Json::Value(ready));
    root.Set("menuVisible", XBase::Json::Value(XBase::Hooks::IsMenuVisible()));
    root.Set("frameDelta", XBase::Json::Value(static_cast<double>(XBase::Hooks::GetFrameDeltaSeconds())));
    if (!ready) return CopyText(root.Serialize(false), buffer, capacity);

    const XBase::Player::PlayerSnapshot player = XBase::Player::GetSnapshot();
    XBase::Json::Value playerValue = Object();
    playerValue.Set("valid", XBase::Json::Value(player.valid));
    playerValue.Set("health", XBase::Json::Value(player.health));
    playerValue.Set("armour", XBase::Json::Value(player.armour));
    playerValue.Set("money", XBase::Json::Value(player.money));
    playerValue.Set("wantedLevel", XBase::Json::Value(player.wantedLevel));
    playerValue.Set("x", XBase::Json::Value(player.position.x));
    playerValue.Set("y", XBase::Json::Value(player.position.y));
    playerValue.Set("z", XBase::Json::Value(player.position.z));
    root.Set("player", playerValue);

    const XBase::Vehicle::VehicleSnapshot vehicle = XBase::Vehicle::GetSnapshot();
    XBase::Json::Value vehicleValue = Object();
    vehicleValue.Set("id", XBase::Json::Value(static_cast<double>(vehicle.id.value)));
    vehicleValue.Set("modelId", XBase::Json::Value(static_cast<double>(vehicle.modelId)));
    vehicleValue.Set("health", XBase::Json::Value(vehicle.health));
    vehicleValue.Set("lights", XBase::Json::Value(vehicle.lights));
    vehicleValue.Set("locked", XBase::Json::Value(vehicle.locked));
    vehicleValue.Set("visible", XBase::Json::Value(vehicle.visible));
    root.Set("vehicle", vehicleValue);

    int hour = 0;
    int minute = 0;
    XBase::World::GetTime(hour, minute);
    XBase::Json::Value world = Object();
    world.Set("hour", XBase::Json::Value(hour));
    world.Set("minute", XBase::Json::Value(minute));
    world.Set("weather", XBase::Json::Value(XBase::World::GetWeather()));
    world.Set("gravity", XBase::Json::Value(XBase::World::GetGravity()));
    root.Set("world", world);
    return CopyText(root.Serialize(false), buffer, capacity);
}

int GameInvoke(
    const char* command,
    const char* argsJson,
    char* outputBuffer,
    std::uint32_t capacity,
    void*) {
    const auto fail = [&](const std::string& message) {
        CopyText(message, outputBuffer, capacity);
        return 0;
    };
    if (!command) return fail("UnknownCommand: empty");
    if (!XBaseBridge::IsWorldReady()) return fail("NotReady: world is not ready");

    const XBase::Json::Value args = XBase::Json::Value::Parse(argsJson ? argsJson : "{}");
    const std::string name = command;
    std::string error;

    if (name == "player.heal") {
        if (!RequireFeature(XBase::FeatureCapability::PlayerBasicState, error)) return fail(error);
        XBase::Player::Heal();
    } else if (name == "player.giveArmour") {
        if (!RequireFeature(XBase::FeatureCapability::PlayerBasicState, error)) return fail(error);
        XBase::Player::GiveArmour();
    } else if (name == "player.setHealth") {
        if (!RequireFeature(XBase::FeatureCapability::PlayerBasicState, error)) return fail(error);
        XBase::Player::SetHealth(static_cast<float>(args["value"].AsNumber()));
    } else if (name == "player.setArmour") {
        if (!RequireFeature(XBase::FeatureCapability::PlayerBasicState, error)) return fail(error);
        XBase::Player::SetArmour(static_cast<float>(args["value"].AsNumber()));
    } else if (name == "player.setMoney") {
        if (!RequireFeature(XBase::FeatureCapability::PlayerBasicState, error)) return fail(error);
        XBase::Player::SetMoney(args["value"].AsInt());
    } else if (name == "player.setWantedLevel") {
        if (!RequireFeature(XBase::FeatureCapability::PlayerBasicState, error)) return fail(error);
        XBase::Player::SetWantedLevel(std::clamp(args["value"].AsInt(), 0, 6));
    } else if (name == "player.clearWanted") {
        if (!RequireFeature(XBase::FeatureCapability::PlayerBasicState, error)) return fail(error);
        XBase::Player::ClearWantedLevel();
    } else if (name == "vehicle.repair") {
        if (!RequireFeature(XBase::FeatureCapability::VehicleBasic, error)) return fail(error);
        XBase::Vehicle::Repair();
    } else if (name == "vehicle.setEngine") {
        if (!RequireFeature(XBase::FeatureCapability::VehicleBasic, error)) return fail(error);
        XBase::Vehicle::SetEngine(args["enabled"].AsBool(true));
    } else if (name == "vehicle.setLights") {
        if (!RequireFeature(XBase::FeatureCapability::VehicleBasic, error)) return fail(error);
        XBase::Vehicle::SetLights(args["enabled"].AsBool(true));
    } else if (name == "vehicle.setLocked") {
        if (!RequireFeature(XBase::FeatureCapability::VehicleBasic, error)) return fail(error);
        XBase::Vehicle::SetLocked(args["enabled"].AsBool(true));
    } else if (name == "vehicle.unflip") {
        if (!RequireFeature(XBase::FeatureCapability::VehicleBasic, error)) return fail(error);
        XBase::Vehicle::Unflip();
    } else if (name == "vehicle.setAlwaysSkidMarks") {
        if (!RequireFeature(XBase::FeatureCapability::VehicleAlwaysSkidMarks, error)) return fail(error);
        if (!XBase::Vehicle::SetAlwaysSkidMarks(args["enabled"].AsBool(true))) {
            return fail("Unsupported: always skid marks");
        }
    } else if (name == "vehicle.setDisableParticles") {
        if (!RequireFeature(XBase::FeatureCapability::VehicleDisableParticles, error)) return fail(error);
        if (!XBase::Vehicle::SetDisableParticles(args["enabled"].AsBool(true))) {
            return fail("Unsupported: vehicle particles");
        }
    } else if (name == "vehicle.setTrafficDensity") {
        if (!RequireFeature(XBase::FeatureCapability::VehicleTrafficDensity, error)) return fail(error);
        const float density = static_cast<float>(args["value"].AsNumber());
        if (!XBase::Vehicle::SetTrafficDensity(density)) {
            return fail("Unsupported: traffic density");
        }
        // 宿主每帧会把 MenuState 推给 XBase，外部入口必须先改宿主状态
        MenuState::VehicleTrafficDensity = density;
    } else if (name == "vehicle.getTrafficDensity") {
        if (!RequireFeature(XBase::FeatureCapability::VehicleTrafficDensity, error)) return fail(error);
        float value = 0.0f;
        if (!XBase::Vehicle::TryGetTrafficDensity(value)) return fail("Unsupported: traffic density");
        XBase::Json::Value result = Object();
        result.Set("value", XBase::Json::Value(static_cast<double>(value)));
        return CopyText(result.Serialize(false), outputBuffer, capacity) > 0;
    } else if (name == "vehicle.getDisableParticles") {
        if (!RequireFeature(XBase::FeatureCapability::VehicleDisableParticles, error)) return fail(error);
        bool value = false;
        if (!XBase::Vehicle::TryGetDisableParticles(value)) return fail("Unsupported: vehicle particles");
        XBase::Json::Value result = Object();
        result.Set("value", XBase::Json::Value(value));
        return CopyText(result.Serialize(false), outputBuffer, capacity) > 0;
    } else if (name == "vehicle.getAlwaysSkidMarks") {
        if (!RequireFeature(XBase::FeatureCapability::VehicleAlwaysSkidMarks, error)) return fail(error);
        bool value = false;
        if (!XBase::Vehicle::TryGetAlwaysSkidMarks(value)) return fail("Unsupported: always skid marks");
        XBase::Json::Value result = Object();
        result.Set("value", XBase::Json::Value(value));
        return CopyText(result.Serialize(false), outputBuffer, capacity) > 0;
    } else if (name == "world.setTime") {
        if (!RequireFeature(XBase::FeatureCapability::WorldTime, error)) return fail(error);
        XBase::World::SetTime(
            std::clamp(args["hour"].AsInt(), 0, 23),
            std::clamp(args["minute"].AsInt(), 0, 59));
    } else if (name == "world.setWeather") {
        if (!RequireFeature(XBase::FeatureCapability::WorldWeather, error)) return fail(error);
        XBase::World::SetWeather(args["id"].AsInt(), args["lock"].AsBool(false));
    } else if (name == "world.setNoWaterPhysics") {
        if (!RequireFeature(XBase::FeatureCapability::WorldNoWaterPhysics, error)) return fail(error);
        MenuState::NoWaterPhysics = args["enabled"].AsBool(true);
        XBase::World::SetNoWaterPhysics(args["enabled"].AsBool(true));
    } else if (name == "world.getNoWaterPhysics") {
        if (!RequireFeature(XBase::FeatureCapability::WorldNoWaterPhysics, error)) return fail(error);
        XBase::Json::Value result = Object();
        result.Set("value", XBase::Json::Value(XBase::World::IsNoWaterPhysics()));
        return CopyText(result.Serialize(false), outputBuffer, capacity) > 0;
    } else if (name == "world.setGravity") {
        if (!RequireFeature(XBase::FeatureCapability::WorldGravity, error)) return fail(error);
        XBase::World::SetGravity(static_cast<float>(args["value"].AsNumber(9.8)));
    } else if (name == "teleport.to") {
        if (!RequireFeature(XBase::FeatureCapability::TeleportBasic, error)) return fail(error);
        if (!XBase::Teleport::To(
                static_cast<float>(args["x"].AsNumber()),
                static_cast<float>(args["y"].AsNumber()),
                static_cast<float>(args["z"].AsNumber()),
                args["interior"].AsInt())) {
            return fail("Teleport rejected");
        }
    } else if (name == "host.message") {
        if (g_runtime && g_runtime->hostQueueMessage) {
            g_runtime->hostQueueMessage(args["text"].AsString().c_str());
        }
    } else {
        return fail("UnknownCommand: " + name);
    }

    return CopyText("{\"ok\":true}", outputBuffer, capacity) > 0;
}

int IsKeyDown(int key, void*) {
    return XBase::Input::IsDown(static_cast<XBase::Input::Key>(key)) ? 1 : 0;
}

float FrameDelta(void*) {
    return XBase::Hooks::GetFrameDeltaSeconds();
}

int WorldReady(void*) {
    return XBaseBridge::IsWorldReady() ? 1 : 0;
}

int MenuVisible(void*) {
    return XBase::Hooks::IsMenuVisible() ? 1 : 0;
}

void QueueMessage(const char* message, void*) {
    if (message && g_runtime && g_runtime->hostQueueMessage) {
        g_runtime->hostQueueMessage(message);
    }
}

void DrawText(float x, float y, std::uint32_t color, const char* value, void*) {
    if (value) XBase::UI::Canvas::Text(XBase::Vec2{x, y}, UnpackColor(color), value);
}

void DrawRectFilled(float x1, float y1, float x2, float y2, std::uint32_t color, void*) {
    XBase::UI::Canvas::RectFilled(
        XBase::Vec2{x1, y1}, XBase::Vec2{x2, y2}, UnpackColor(color));
}

void DrawRect(
    float x1, float y1, float x2, float y2,
    std::uint32_t color, float thickness, void*) {
    XBase::UI::Canvas::Rect(
        XBase::Vec2{x1, y1}, XBase::Vec2{x2, y2}, UnpackColor(color), thickness);
}

void DrawLine(
    float x1, float y1, float x2, float y2,
    std::uint32_t color, float thickness, void*) {
    XBase::UI::Canvas::Line(
        XBase::Vec2{x1, y1}, XBase::Vec2{x2, y2}, UnpackColor(color), thickness);
}

void GetDisplaySize(float* width, float* height, void*) {
    const XBase::Vec2 size = XBase::UI::GetDisplaySize();
    if (width) *width = size.x;
    if (height) *height = size.y;
}

void OnGameInit(void*) {
    if (g_modGameInit) g_modGameInit(g_modUserData);
}

bool AnyPluginActive() {
    if (!g_runtime || !g_runtime->pluginsListJson) return false;
    std::vector<char> buffer(4096);
    int needed = g_runtime->pluginsListJson(
        buffer.data(), static_cast<std::uint32_t>(buffer.size()));
    if (needed <= 0) return false;
    if (needed > static_cast<int>(buffer.size())) {
        buffer.assign(static_cast<std::size_t>(needed), '\0');
        needed = g_runtime->pluginsListJson(
            buffer.data(), static_cast<std::uint32_t>(buffer.size()));
        if (needed <= 0) return false;
    }
    const XBase::Json::Value root = XBase::Json::Value::Parse(std::string(buffer.data()));
    const XBase::Json::Value& plugins = root["plugins"];
    for (std::size_t i = 0; i < plugins.Size(); ++i) {
        if (plugins[i]["active"].AsBool(false)) return true;
    }
    return false;
}

void OnProcess(void*) {
    // 先同步面板可见性，Menu::Process 同帧就能据此决定是否保持渲染
    if (g_runtime && g_runtime->panelIsVisible) {
        const bool visible = g_runtime->panelIsVisible() != 0;
        if (visible != g_panelVisible) {
            g_panelVisible = visible;
            // 共享运行时的面板在宿主托管渲染时不会自己封锁输入，必须由模组补上
            XBase::Hooks::SetBackgroundInputActive(visible);
        }
    }
    if (g_modProcess) g_modProcess(g_modUserData);
    // XMenu 仍通过静态 Host API 投递提示；共享运行时接管分发后必须由这里补刷
    XBase::Host::FlushPendingMessage();
    const std::uint64_t now = GetTickCount64();
    if (now - g_pluginsPollAt >= 500) {
        g_pluginsPollAt = now;
        g_pluginsWantRender = AnyPluginActive();
    }
}

} // namespace

namespace XMenuPluginHost {

bool Install(void (*onGameInit)(void*), void (*onProcess)(void*), void* userData) {
    if (g_installed) return true;
    if (!onGameInit || !onProcess) {
        Log::Error("XPlugins: 宿主回调不能为空");
        return false;
    }
    const XBaseRuntime* table = LoadRuntime();
    if (!table || table->abiVersion < XBASE_ABI_VERSION
        || table->size < XBASE_ABI_PLUGINS_OFFSET + sizeof(void*)
        || !table->setHostServices || !table->pluginsRender) {
        Log::Error("XPlugins: 共享运行时缺少 v5 插件接口");
        return false;
    }
    if (table->acquire && table->acquire("XMenu") == 0) {
        Log::Error("XPlugins: 共享运行时 acquire 失败");
        return false;
    }

    XBaseHostServices services{};
    services.size = sizeof(services);
    services.abiVersion = XBASE_ABI_VERSION;
    services.owner = "XMenu";
    services.userData = nullptr;
    services.panelMount = &PanelMount;
    services.panelUnmount = &PanelUnmount;
    services.panelBindValue = &PanelBindValue;
    services.panelBindText = &PanelBindText;
    services.panelBindAction = &PanelBindAction;
    services.panelNotifyChanged = &PanelNotifyChanged;
    services.panelNotifyTextChanged = &PanelNotifyTextChanged;
    services.panelAvailable = &PanelAvailable;
    services.panelShow = &PanelShow;
    services.panelHide = &PanelHide;
    services.gameSnapshot = &GameSnapshot;
    services.gameInvoke = &GameInvoke;
    services.isKeyDown = &IsKeyDown;
    services.frameDelta = &FrameDelta;
    services.worldReady = &WorldReady;
    services.menuVisible = &MenuVisible;
    services.queueMessage = &QueueMessage;
    services.drawText = &DrawText;
    services.drawRectFilled = &DrawRectFilled;
    services.drawRect = &DrawRect;
    services.drawLine = &DrawLine;
    services.getDisplaySize = &GetDisplaySize;

    if (!table->setHostServices(&services)) {
        if (table->release) table->release("XMenu");
        Log::Error("XPlugins: setHostServices 被拒绝");
        return false;
    }
    if (!table->hostInstall || !table->hostInstall(&OnGameInit, &OnProcess, nullptr)) {
        table->clearHostServices();
        if (table->release) table->release("XMenu");
        Log::Error("XPlugins: hostInstall 失败");
        return false;
    }

    g_runtime = table;
    g_modGameInit = onGameInit;
    g_modProcess = onProcess;
    g_modUserData = userData;
    g_installed = true;
    Log::Info("XPlugins: 宿主服务桥已注册");
    return true;
}

void Shutdown() {
    if (!g_runtime) return;
    if (g_panelVisible) {
        XBase::Hooks::SetBackgroundInputActive(false);
    }
    g_panelVisible = false;
    g_pluginsWantRender = false;
    g_pluginsPollAt = 0;
    g_modGameInit = nullptr;
    g_modProcess = nullptr;
    g_modUserData = nullptr;
    if (g_runtime->clearHostServices) g_runtime->clearHostServices();
    if (g_runtime->hostShutdown) g_runtime->hostShutdown();
    if (g_runtime->release) g_runtime->release("XMenu");
    g_runtime = nullptr;
    g_installed = false;
    g_runtimeModule = 0;
}

void RenderPlugins() {
    if (g_runtime && g_runtime->pluginsRender) g_runtime->pluginsRender();
}

bool WantsBackgroundRender() {
    return g_pluginsWantRender || g_panelVisible;
}

} // namespace XMenuPluginHost
