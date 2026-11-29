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
    float maxHealth = 0.0f;
    bool valid = false;
    std::uint64_t updatedAtMs = 0;
};

struct WeaponSnapshot {
    std::uint32_t hash = 0;
    int quantity = 0;
    int actualQuantity = 0;
    bool dispatched = false;
    bool verified = false;
    bool infiniteAmmo = false;
    std::uint64_t updatedAtMs = 0;
};

struct VehicleSnapshot {
    Entity vehicle;
    Vector3 position;
    Vector3 rotation;
    bool upsideDown = false;
    bool valid = false;
    std::uint64_t updatedAtMs = 0;
};

struct WorldSnapshot {
    int hour = 0;
    int minute = 0;
    int second = 0;
    bool clockPaused = false;
    bool valid = false;
    std::uint64_t updatedAtMs = 0;
};

struct CashSnapshot {
    std::int64_t amount = 0;
    bool valid = false;
    bool available = false;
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

// 生命值：通过 SET_ENTITY_HEALTH / GET_PED_MAX_HEALTH 操作本地 Ped。
bool SetPlayerHealth(float health);
bool RefillPlayerHealth();

bool RefillPlayerStamina();
bool SetWantedLevel(int level);
bool ClearWantedLevel();
// 冻结通缉：由 XBase 在每次快照刷新时重发指定星级，作用域仅限本地玩家。
bool FreezeWantedLevel(bool enabled, int level);
[[nodiscard]] bool WantedLevelFrozen();

// 武器：GTA VI 使用物品/库存类 Native，全部为实验性能力，失败时只记录日志。
bool SetPlayerInfiniteAmmo(bool enabled, std::uint32_t weaponHash);
bool GiveWeapon(std::uint32_t weaponHash, int quantity);
bool SetWeaponAmmo(std::uint32_t weaponHash, int count);
[[nodiscard]] bool PlayerInfiniteAmmo();
[[nodiscard]] WeaponSnapshot GetWeaponSnapshot();
// 武器 Native 是否在当前游戏版本可用，供菜单和日志自检。
struct WeaponDiagnostics {
    bool giveItem = false;
    bool setCount = false;
    bool inventory = false;
    bool infiniteAmmo = false;
    bool clearInfiniteAmmo = false;
};
[[nodiscard]] WeaponDiagnostics GetWeaponDiagnostics();

// 现金：直接操作本地玩家库存中的现金物品，并在写入后回读确认。
// 只支持已验证的版本档；库存未就绪或版本不匹配时返回明确错误。
[[nodiscard]] CashSnapshot GetCashSnapshot();
bool SetCash(std::int64_t amount);
bool AddCash(std::int64_t delta);

bool TeleportToWaypoint(bool includeVehicle);
bool TeleportTo(float x, float y, float z, bool includeVehicle);
bool TeleportVehicleToWaypoint();

// 载具：全部只作用于当前乘坐的载具。
bool RepairVehicle();
bool SetVehicleEngine(bool on);
bool SetVehiclePreset(std::int32_t presetHash);
bool AddVehicleRecipe(std::int32_t recipeHash);
bool RemoveVehicleRecipe(std::int32_t recipeHash);
bool SetVehicleExtra(std::int32_t extraId, bool enabled);
bool SetVehicleDirtLevel(float level);
bool FlipVehicleUpright();

// 世界时间。
[[nodiscard]] WorldSnapshot GetWorldSnapshot();
bool SetClockTime(int hour, int minute, int second, bool fireEvent = false);
bool AddClockTime(int hours, int minutes, int seconds);
bool PauseClock(bool paused);

} // namespace XBase::VI
