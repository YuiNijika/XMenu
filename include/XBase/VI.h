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
    int health = 0;
    int maxHealth = 0;
    float stamina = 0.0f;
    float maxStamina = 0.0f;
    bool armourAvailable = false;
    // 最近一次「补满各部位护甲」实际写入成功的部位数，供界面确认结果
    int armourParts = 0;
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

struct VehicleCatalogEntry {
    std::uint64_t model = 0;
    const char* internalName = "";
    const char* displayName = "";
    int category = 0;
};

struct VehicleSpawnStatus {
    bool busy = false;
    bool submitted = false;
    bool detected = false;
    std::uint64_t model = 0;
    Entity vehicle;
    const char* state = "idle";
    std::uint64_t startedAtMs = 0;
};

struct WorldSnapshot {
    int hour = 0;
    int minute = 0;
    int second = 0;
    bool clockPaused = false;
    float timeScale = 1.0f;
    std::uint32_t weather = 0;
    std::uint32_t weatherNext = 0;
    float weatherBlend = 0.0f;
    bool weatherFrozen = false;
    bool weatherValid = false;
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
// 已知版本的游戏主映像是否已加载；启动期用于等待 victory-image 之类的模块。
[[nodiscard]] bool GameImageReady();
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
struct StaminaModifiersSnapshot {
    bool available = false;
    bool active = false;
    float depletion = 0.0f;
    float recharge = 0.0f;
    float originalDepletion = 0.0f;
    float originalRecharge = 0.0f;
};

enum class Protection {
    NoRagdoll,
    Invisible,
    LongBreath,
    BulletproofTyres,
    Noclip,
};

struct ProtectionState {
    bool noRagdollAvailable = false;
    bool invisibleAvailable = false;
    bool longBreathAvailable = false;
    bool bulletproofTyresAvailable = false;
    bool noclipAvailable = false;
    bool noRagdoll = false;
    bool invisible = false;
    bool longBreath = false;
    bool bulletproofTyres = false;
    bool noclip = false;
    float noclipSpeed = 10.0f;
};

struct TeleportStatus {
    bool busy = false;
    bool placed = false;
    Vector3 target;
    const char* state = "idle";
    std::uint64_t startedAtMs = 0;
};

struct SavedLocation {
    const char* name = "";
    Vector3 position;
    float heading = 0.0f;
};

struct ProgressState {
    bool attributesAvailable = false;
    bool relationshipAvailable = false;
    bool criminalAvailable = false;
    bool cashTransactionAvailable = false;
    bool cashTransactionActive = false;
    bool relationshipPending = false;
    bool criminalPending[2] = {false, false};
    const char* state = "idle";
};

[[nodiscard]] StaminaModifiersSnapshot GetStaminaModifiers();
bool SetStaminaModifiers(float depletion, float recharge);
bool ResetStaminaModifiers();
bool SetWantedLevel(int level);
bool ClearWantedLevel();
bool SetMaxWantedLevel(int level);
[[nodiscard]] int GetMaxWantedLevel();
// 冻结通缉：由 XBase 在每次快照刷新时重发指定星级，作用域仅限本地玩家。
bool FreezeWantedLevel(bool enabled, int level);
[[nodiscard]] bool WantedLevelFrozen();

// 防护开关只作用于当前 Ped；防弹轮胎和穿墙在载具内作用于当前载具。
// 关闭、切换实体或卸载时恢复启用前的原始状态。
[[nodiscard]] ProtectionState GetProtectionState();
bool SetProtection(Protection feature, bool enabled);
bool SetNoclipSpeed(float speed);
bool RefillPlayerArmour();

// 武器：通过库存集合定位物品实例并回读数量；发放走引擎自己的加物品事务
// （inventory+0x190 哈希表），不经过 GIVE_ITEM 的在线库存服务。
// 传入 WEAPONSPEC_* 会被库存服务静默丢弃，WeaponItemHash 用于把规格转换成
// 玩家向的 WEAPONPRESET_* 物品 hash；NPC 的 AMBIENT 配方不进玩家库存。
// 未收录的规格返回 0，调用方应如实报告不支持。
[[nodiscard]] std::uint32_t WeaponItemHash(std::uint32_t weaponSpecHash);
bool SetPlayerInfiniteAmmo(bool enabled, std::uint32_t weaponHash);
bool GiveWeapon(std::uint32_t weaponHash, int quantity);
bool SetWeaponAmmo(std::uint32_t weaponHash, int count);
[[nodiscard]] bool PlayerInfiniteAmmo();
[[nodiscard]] WeaponSnapshot GetWeaponSnapshot();
// 武器 Native 是否在当前游戏版本可用，供菜单和日志自检。
struct WeaponDiagnostics {
    bool giveItem = false;
    bool giveWeapon = false;
    bool setCount = false;
    bool inventory = false;
    bool infiniteAmmo = false;
    bool currentWeaponAmmoRefill = false;
};
[[nodiscard]] WeaponDiagnostics GetWeaponDiagnostics();
bool RefillCurrentWeaponAmmo();

// 现金：直接操作本地玩家库存中的现金物品，并在写入后回读确认。
// 只支持已验证的版本档；库存未就绪或版本不匹配时返回明确错误。
[[nodiscard]] CashSnapshot GetCashSnapshot();
bool SetCash(std::int64_t amount);
// queued=true 表示存档还没有现金条目，已改为提交游戏内现金奖励交易。
bool AddCash(std::int64_t delta, bool* queued = nullptr);

bool TeleportToWaypoint(bool includeVehicle);
bool TeleportTo(float x, float y, float z, bool includeVehicle);
bool TeleportVehicleToWaypoint();
[[nodiscard]] TeleportStatus GetTeleportStatus();
void CancelTeleport();

// 地点收藏保存在 %LOCALAPPDATA%\XBase\XMenuVI\locations.txt，名称为 UTF-8。
[[nodiscard]] int GetSavedLocationCount();
[[nodiscard]] const SavedLocation* GetSavedLocation(int index);
bool SaveCurrentLocation(const char* name);
bool TeleportToSavedLocation(int index);
bool DeleteSavedLocation(int index);
void ReloadSavedLocations();

// 载具：全部只作用于当前乘坐的载具。
bool RepairVehicle();
bool SetVehicleEngine(bool on);
bool SetVehiclePreset(std::int32_t presetHash);
bool AddVehicleRecipe(std::int32_t recipeHash);
bool RemoveVehicleRecipe(std::int32_t recipeHash);
bool SetVehicleExtra(std::int32_t extraId, bool enabled);
bool SetVehicleDirtLevel(float level);
bool FlipVehicleUpright();
bool RefillVehicleFuel();
[[nodiscard]] bool VehicleNitroAvailable();
bool SetVehicleNitro(bool enabled);
[[nodiscard]] bool VehicleNitroEnabled();

// 载具生成：目录来自已验证的车型表，只在前方 5-30 米生成一辆。
// 请求提交后不会再重复提交，20 秒内未确认则结束并释放模型请求。
[[nodiscard]] int GetVehicleCatalogCount();
[[nodiscard]] const VehicleCatalogEntry* GetVehicleCatalogEntry(int index);
[[nodiscard]] const char* GetVehicleCategoryName(int category);
[[nodiscard]] const char* GetVehicleCategoryNameEn(int category);
[[nodiscard]] bool VehicleSpawnAvailable();
bool SpawnVehicle(std::uint64_t model, float distance);
bool SpawnCurrentVehicle(float distance);
void CancelVehicleSpawn();
[[nodiscard]] VehicleSpawnStatus GetVehicleSpawnStatus();

// 世界时间。
[[nodiscard]] WorldSnapshot GetWorldSnapshot();
bool SetClockTime(int hour, int minute, int second, bool fireEvent = false);
bool AddClockTime(int hours, int minutes, int seconds);
bool PauseClock(bool paused);
[[nodiscard]] bool TimeScaleAvailable();
[[nodiscard]] float GetTimeScale();
bool SetTimeScale(float scale);
bool RestoreTimeScale();

// 天气使用游戏已经加载的天气 hash 列表，拒绝未加载的条目。
[[nodiscard]] bool WeatherAvailable();
int GetWeatherTypes(std::uint32_t* hashes, int capacity);
bool SetWeather(std::uint32_t weatherHash);
bool RestoreWeather();

// 角色进度：属性等级 0-100、伴侣点数 0-100、犯罪档案 0-3。
// 变更通过游戏 Native 分步提交，关闭菜单不会撤销已确认的存档数据。
[[nodiscard]] ProgressState GetProgressState();
bool SetCharacterAttributes(
    int character, int health, int stamina, int melee, int focus);
bool SetRelationshipPoints(int points);
bool SetCriminalRecord(int character, int level);

// 交易式加现金：每批最多 100000，余额回读确认后才提交下一批。
[[nodiscard]] bool CashTransactionAvailable();
bool AddCashByTransaction(std::int64_t amount);

} // namespace XBase::VI
