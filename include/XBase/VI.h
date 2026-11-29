#pragma once

#include <cstddef>
#include <cstdint>

// GTA VI 专用能力层。
//
// VI 没有公开 SDK，也没有可复用的 plugin-sdk 布局；这里的接口只通过运行时
// 识别、PE 特征扫描与 Native handler 调用实现，所有动作都在游戏脚本线程排队。
// 未识别的版本默认拒绝安装 hook，只有显式允许未知版本时才进入诊断模式。

namespace XBase::VI {

struct Entity {
    std::uint64_t low = 0;
    std::uint64_t high = 0;

    bool operator==(const Entity&) const = default;

    [[nodiscard]] bool IsValid() const { return low != 0 || high != 0; }
    [[nodiscard]] explicit operator bool() const { return IsValid(); }
};

struct Vector3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

enum class RuntimeState {
    Uninitialized,
    Probing,
    Ready,
    ProfileMismatch,
    PatternMismatch,
    HookFailed,
    Shutdown,
};

struct RuntimeInfo {
    RuntimeState state = RuntimeState::Uninitialized;
    bool ready = false;
    bool hookInstalled = false;
    bool profileValidated = false;
    std::uint32_t imageTimestamp = 0;
    std::uint32_t imageSize = 0;
    std::uintptr_t imageBase = 0;
    std::size_t handlerCount = 0;
    const char* profile = "unknown";
    const char* status = "";
};

struct PlayerSnapshot {
    Entity ped;
    Vector3 position;
    bool valid = false;
    std::uint64_t updatedAtMs = 0;
};

struct VehicleSnapshot {
    Entity vehicle;
    Vector3 position;
    bool valid = false;
    std::uint64_t updatedAtMs = 0;
};

// 必须在游戏进程内调用。allowUnknownProfile=false 时只接受已验证的版本档。
bool Initialize(bool allowUnknownProfile);
// 返回 false 表示脚本更新 hook 未能安全移除；调用方必须保持 DLL 加载。
bool Shutdown();
[[nodiscard]] bool IsReady();
[[nodiscard]] RuntimeInfo GetRuntimeInfo();
[[nodiscard]] const char* LastError();

[[nodiscard]] bool HasHandler(std::uint64_t hash);
[[nodiscard]] bool HandlersAvailable();

// 刷新玩家/载具快照；内部节流，菜单可以每帧调用。
bool Refresh();
[[nodiscard]] PlayerSnapshot GetPlayerSnapshot();
[[nodiscard]] VehicleSnapshot GetVehicleSnapshot();

// 持久开关由 XBase 持有，检测到新 Ped/载具后自动重发。
bool SetPlayerInvincible(bool enabled);
bool SetVehicleInvincible(bool enabled);
[[nodiscard]] bool PlayerInvincible();
[[nodiscard]] bool VehicleInvincible();

bool RefillPlayerStamina();
bool SetWantedLevel(int level);
bool ClearWantedLevel();

bool TeleportToWaypoint(bool includeVehicle);
bool TeleportTo(float x, float y, float z, bool includeVehicle);
bool TeleportVehicleToWaypoint();

} // namespace XBase::VI
