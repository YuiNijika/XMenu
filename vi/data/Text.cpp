#include "data/Text.hpp"

#include <Windows.h>

#include <string>

namespace xmv {
namespace {

struct Entry {
    Text key;
    const char* zh;
    const char* en;
};

constexpr Entry kEntries[] = {
    {Text::AppTitle, "XMenu · GTA VI", "XMenu · GTA VI"},
    {Text::AppSubtitle, "单人模式修改器", "Single-player trainer"},
    {Text::AppVersion, "v0.1.3-rc", "v0.1.3-rc"},
    {Text::AppAuthor, "鼠子(YuiNijika)", "YuiNijika"},
    {Text::AppDescription, "沿用 XMenu 的界面与配置习惯，运行时能力由 XBase 统一封装。",
        "Uses the familiar XMenu layout and configuration, with runtime access encapsulated by XBase."},

    {Text::NavSession, "会话", "Session"},
    {Text::NavPlayer, "玩家", "Player"},
    {Text::NavWeapon, "武器", "Weapon"},
    {Text::NavVehicle, "载具", "Vehicle"},
    {Text::NavWorld, "世界", "World"},
    {Text::NavNative, "Native", "Native"},
    {Text::NavSettings, "设置", "Settings"},
    {Text::NavLog, "日志", "Log"},
    {Text::NavAbout, "关于", "About"},

    {Text::CommonOn, "已开启", "On"},
    {Text::CommonOff, "已关闭", "Off"},
    {Text::CommonApply, "应用", "Apply"},
    {Text::CommonSave, "保存设置", "Save settings"},
    {Text::CommonSaved, "已保存", "Saved"},
    {Text::CommonRefresh, "刷新", "Refresh"},
    {Text::CommonCopy, "复制", "Copy"},
    {Text::CommonCopied, "已复制", "Copied"},
    {Text::CommonUnavailable, "不可用", "Unavailable"},
    {Text::CommonUnknown, "未知", "Unknown"},
    {Text::CommonNone, "无", "None"},
    {Text::CommonYes, "是", "Yes"},
    {Text::CommonNo, "否", "No"},
    {Text::CommonHint, "M 打开菜单，Esc 关闭；拖动顶部可以移动窗口。",
        "M opens the menu, Esc closes it; drag the title area to move the window."},
    {Text::CommonEnabled, "已启用", "Enabled"},
    {Text::CommonDisabled, "已禁用", "Disabled"},
    {Text::CommonWaiting, "等待中", "Waiting"},
    {Text::CommonReady, "就绪", "Ready"},
    {Text::CommonFailed, "失败", "Failed"},
    {Text::CommonExperimental, "实验性", "Experimental"},

    {Text::SessionTitle, "会话与运行时", "Session and runtime"},
    {Text::SessionPid, "进程 PID", "Process PID"},
    {Text::SessionModule, "游戏模块", "Game module"},
    {Text::SessionProfile, "版本档", "Profile"},
    {Text::SessionImageBase, "映像基址", "Image base"},
    {Text::SessionTimestamp, "PE 时间戳", "PE timestamp"},
    {Text::SessionImageSize, "映像大小", "Image size"},
    {Text::SessionHandlers, "Native handler 数", "Native handlers"},
    {Text::SessionHook, "脚本更新 Hook", "Script update hook"},
    {Text::SessionNative, "Native 状态", "Native state"},
    {Text::SessionReinit, "重新探测 Native", "Probe Native again"},
    {Text::SessionNote, "XBase 通过 PE 时间戳、映像大小和特征码识别版本；未验证版本默认拒绝安装 Hook。",
        "XBase validates the PE timestamp, image size and signatures; unverified builds are rejected by default."},
    {Text::SessionStatus, "状态", "Status"},
    {Text::SessionLogFile, "日志文件", "Log file"},
    {Text::SessionConfigFile, "配置文件", "Config file"},

    {Text::PlayerTitle, "玩家", "Player"},
    {Text::PlayerGod, "本地角色无敌", "Local player invincible"},
    {Text::PlayerGodHint, "只作用于本地玩家；检测到新的 Ped 后自动重发，切换载具或重生仍有效。",
        "Applies only to the local player and is re-applied when a new Ped appears."},
    {Text::PlayerStamina, "补满体力", "Refill stamina"},
    {Text::PlayerHealth, "回满血量", "Refill health"},
    {Text::PlayerHealthValue, "血量", "Health"},
    {Text::PlayerMaxHealth, "生命上限", "Max health"},
    {Text::PlayerHeal, "设置血量", "Set health"},
    {Text::PlayerHealthHint, "血量通过 SET_ENTITY_HEALTH 写入，只作用于本地角色；读数来自 GET_PED_MAX_HEALTH。",
        "Health is written through SET_ENTITY_HEALTH for the local player only; the maximum comes from GET_PED_MAX_HEALTH."},
    {Text::PlayerWanted, "通缉星级", "Wanted level"},
    {Text::PlayerSetWanted, "设置通缉", "Set wanted level"},
    {Text::PlayerClearWanted, "消除通缉", "Clear wanted level"},
    {Text::PlayerFreezeWanted, "冻结通缉", "Freeze wanted level"},
    {Text::PlayerFreezeWantedHint, "冻结后由 XBase 每 0.4 秒重发当前星级，只作用于本地玩家。",
        "While frozen, XBase re-applies the selected level every 0.4 seconds to the local player only."},
    {Text::PlayerWantedHint, "通缉星级上限为 6；设置时会同时把全局通缉上限固定为 6。",
        "Wanted level is capped at 6; setting it also fixes the global maximum at 6."},
    {Text::PlayerTeleportWaypoint, "传送到地图标点", "Teleport to waypoint"},
    {Text::PlayerTeleportVehicle, "载具一并传送", "Teleport vehicle too"},
    {Text::PlayerTeleportCoords, "传送到坐标", "Teleport to coordinates"},
    {Text::PlayerTeleportApply, "应用坐标传送", "Teleport"},
    {Text::PlayerCopyPosition, "复制坐标", "Copy position"},
    {Text::PlayerPositionCopied, "坐标已复制", "Position copied"},
    {Text::PlayerPed, "本地 Ped", "Local Ped"},
    {Text::PlayerPosition, "坐标", "Position"},
    {Text::PlayerReady, "本地玩家与 Native 已就绪", "Local player and Natives are ready"},
    {Text::PlayerNotReady, "等待进入游戏世界", "Waiting for the game world"},
    {Text::PlayerActionQueued, "动作已排入游戏脚本线程", "Action queued on the game thread"},
    {Text::PlayerHealthNote, "生命、通缉与传送都只作用于本地玩家；武器与载具操作可在对应页面选择目标。",
        "Health, wanted level and teleport apply to the local player only; weapon and vehicle actions are scoped on their own pages."},

    {Text::VehicleTitle, "载具", "Vehicle"},
    {Text::VehicleGod, "当前载具无敌", "Current vehicle invincible"},
    {Text::VehicleGodHint, "只作用于当前乘坐的载具；切换载具时会先还原上一辆，不会影响其他车辆。",
        "Applies only to the occupied vehicle and restores the previous one on switch."},
    {Text::VehicleTeleportWaypoint, "载具传送到地图标点", "Teleport vehicle to waypoint"},
    {Text::VehicleCurrent, "当前载具实体", "Current vehicle entity"},
    {Text::VehiclePosition, "载具坐标", "Vehicle position"},
    {Text::VehicleNone, "当前未乘坐载具", "Not in a vehicle"},
    {Text::VehicleRepair, "一键修车", "Repair vehicle"},
    {Text::VehicleEngineOn, "点火", "Engine on"},
    {Text::VehicleEngineOff, "熄火", "Engine off"},
    {Text::VehicleFlip, "扶正载具", "Flip vehicle upright"},
    {Text::VehiclePreset, "外观预设", "Appearance preset"},
    {Text::VehiclePresetApply, "应用外观预设", "Apply appearance preset"},
    {Text::VehicleRecipe, "改装配方 Hash", "Tuning recipe hash"},
    {Text::VehicleRecipeAdd, "添加改装配方", "Add tuning recipe"},
    {Text::VehicleRecipeRemove, "移除改装配方", "Remove tuning recipe"},
    {Text::VehicleExtra, "额外件索引", "Extra part index"},
    {Text::VehicleExtraApply, "应用额外件", "Apply extra part"},
    {Text::VehicleExtraEnabled, "启用额外件", "Enable extra part"},
    {Text::VehicleDirt, "脏污程度", "Dirt level"},
    {Text::VehicleDirtApply, "设置脏污程度", "Set dirt level"},
    {Text::VehicleActions, "载具状态与外观", "Vehicle state and appearance"},
    {Text::VehicleNote, "所有载具操作只作用于当前乘坐的载具；切换载具或下车后不会继续影响其他车辆。",
        "Every vehicle action applies to the occupied vehicle only and never carries over to other vehicles."},

    {Text::WeaponTitle, "武器", "Weapon"},
    {Text::WeaponSelect, "武器", "Weapon"},
    {Text::WeaponModel, "武器 Hash", "Weapon hash"},
    {Text::WeaponQuantity, "获取数量", "Give quantity"},
    {Text::WeaponGive, "获取武器", "Give weapon"},
    {Text::WeaponInfiniteAmmo, "无限弹药", "Infinite ammo"},
    {Text::WeaponInfiniteAmmoHint, "只给所选武器打上无限弹药标记；关闭时清除本地角色的无限弹药标记。",
        "Marks the selected weapon as infinite ammo; disabling clears the local player's infinite-ammo flag."},
    {Text::WeaponAmmo, "弹药数量", "Ammo count"},
    {Text::WeaponSetAmmo, "设置弹药", "Set ammo"},
    {Text::WeaponNote, "GTA VI 使用库存/物品类 Native 处理武器，部分操作在离线模式可能无效；失败只记录日志，不会影响游戏。",
        "GTA VI handles weapons through inventory/item Natives; some actions may not work offline. Failures are logged and never affect the game process."},
    {Text::WeaponExperimental, "实验性", "Experimental"},

    {Text::WorldTitle, "世界", "World"},
    {Text::WorldClock, "当前时间", "Current time"},
    {Text::WorldHour, "小时", "Hour"},
    {Text::WorldMinute, "分钟", "Minute"},
    {Text::WorldSecond, "秒", "Second"},
    {Text::WorldSetTime, "设置时间", "Set time"},
    {Text::WorldAddHour, "前进 1 小时", "Advance 1 hour"},
    {Text::WorldPauseClock, "暂停游戏时钟", "Pause game clock"},
    {Text::WorldPaused, "时钟已暂停", "Clock paused"},
    {Text::WorldRunning, "时钟运行中", "Clock running"},
    {Text::WorldNote, "时间操作只改变单人世界时钟，不冻结任务脚本计时器。",
        "Time controls change the single-player world clock only; they do not freeze mission-script timers."},

    {Text::NativeTitle, "Native 诊断", "Native diagnostics"},
    {Text::NativeCount, "已解析 handler", "Resolved handlers"},
    {Text::NativeHash, "Native hash", "Native hash"},
    {Text::NativeLookup, "查询 handler", "Look up handler"},
    {Text::NativeFound, "已找到 handler", "Handler found"},
    {Text::NativeMissing, "未找到 handler", "Handler not found"},
    {Text::NativeInvalid, "请输入十进制或 0x 开头的 64 位 hash", "Enter a decimal or 0x-prefixed 64-bit hash"},
    {Text::NativeKnown, "本版绑定的 Native", "Natives bound by this build"},
    {Text::NativeBound, "已绑定", "Bound"},
    {Text::NativeNote, "查询只读 handler 表，不会调用游戏函数；真正的调用全部由 XBase 在脚本线程排队。",
        "Lookup only reads the handler table. XBase queues all real calls on the script thread."},

    {Text::SettingsTitle, "设置", "Settings"},
    {Text::SettingsLanguage, "界面语言", "Language"},
    {Text::SettingsTheme, "主题", "Theme"},
    {Text::SettingsThemeDark, "XMenu 深色", "XMenu Dark"},
    {Text::SettingsThemeMidnight, "午夜蓝", "Midnight"},
    {Text::SettingsHotkey, "呼出按键", "Hotkey"},
    {Text::SettingsWidth, "窗口宽度", "Window width"},
    {Text::SettingsHeight, "窗口高度", "Window height"},
    {Text::SettingsUnknown, "允许未知版本（仅诊断）", "Allow unknown build (diagnostics only)"},
    {Text::SettingsStackTrace, "错误日志附带栈回溯", "Attach stack traces to error logs"},
    {Text::SettingsSave, "保存设置", "Save settings"},
    {Text::SettingsRestartHint, "窗口尺寸在下次打开菜单时生效；按键支持 M、Insert、Home、Delete 与 F1–F12。",
        "Window size applies the next time the menu opens. Hotkeys: M, Insert, Home, Delete and F1-F12."},
    {Text::SettingsReloadNative, "重新初始化 Native", "Reinitialize Native"},

    {Text::LogTitle, "运行日志", "Runtime log"},
    {Text::LogEmpty, "暂无日志", "No log entries"},
    {Text::LogNote, "日志写入 XBase\\Mods\\XMenu\\debug.log，错误可按设置附带栈回溯。",
        "Logs are written to XBase\\Mods\\XMenu\\debug.log; errors include stack traces when enabled."},
    {Text::LogClearView, "清空视图", "Clear view"},

    {Text::AboutTitle, "关于 XMenu", "About XMenu"},
    {Text::AboutGithub, "GitHub", "GitHub"},
    {Text::AboutSite, "GTAMODX", "GTAMODX"},
    {Text::AboutCredits, "界面和配置遵循 XMenu；GTA VI 运行时识别、Native 调用和热更新接口由 XBase 提供。",
        "UI and configuration follow XMenu. GTA VI runtime discovery, Native calls and hot reload are provided by XBase."},
    {Text::AboutDisclaimer, "仅用于单人模式。请勿在多人模式使用，修改器可能违反服务条款。",
        "Single-player only. Do not use online; mods may violate service terms."},
    {Text::AboutWarning, "GTA VI 没有公开 SDK，功能只在已验证版本上开放；未知版本仅供诊断。",
        "GTA VI has no public SDK. Features are enabled only on verified builds; unknown builds are diagnostic-only."},

    {Text::StatusRuntimeMissing, "Native 运行时尚未就绪", "Native runtime is not ready"},
    {Text::StatusActionQueued, "动作已排队", "Action queued"},
    {Text::StatusActionFailed, "动作未能排队", "Action could not be queued"},
    {Text::StatusConfigSaved, "配置已保存", "Configuration saved"},
    {Text::StatusInvalidInput, "输入无效", "Invalid input"},
    {Text::StatusNoWaypoint, "当前没有可用的地图标点", "No waypoint is available"},
    {Text::StatusNativeRunning, "Native 运行时已就绪", "Native runtime ready"},
    {Text::StatusNativeStopped, "Native 运行时已停止", "Native runtime stopped"},
    {Text::StatusNativeInit, "正在探测 Native 运行时", "Probing Native runtime"},
    {Text::StatusUnloadBlocked, "Hook 无法安全移除，DLL 将保持加载", "Hook could not be removed safely; the DLL stays loaded"},
    {Text::StatusAlreadyLoaded, "菜单已加载", "Menu already loaded"},
    {Text::StatusMenuShown, "菜单已显示", "Menu shown"},
    {Text::StatusHealthSet, "血量已设置", "Health applied"},
    {Text::StatusWeaponGiven, "武器已发放", "Weapon given"},
    {Text::StatusAmmoSet, "弹药已设置", "Ammo applied"},
    {Text::StatusVehicleRepaired, "载具已维修", "Vehicle repaired"},
    {Text::StatusVehicleUpdated, "载具设置已应用", "Vehicle setting applied"},
    {Text::StatusClockUpdated, "时间已更新", "Clock updated"},
};

Language g_language = Language::Chinese;

const Entry* Find(Text key) {
    for (const Entry& entry : kEntries) {
        if (entry.key == key) return &entry;
    }
    return nullptr;
}

} // namespace

const char* T(Text text, Language language) {
    const Entry* entry = Find(text);
    if (!entry) return "!missing!";
    return language == Language::English ? entry->en : entry->zh;
}

const char* LanguageName(Language language) {
    return language == Language::English ? "English" : "简体中文";
}

void SetLanguage(const std::string_view& code) {
    g_language = code == "en" ? Language::English : Language::Chinese;
}

Language CurrentLanguage() {
    return g_language;
}

Language ParseLanguage(const std::string& code) {
    return code == "en" ? Language::English : Language::Chinese;
}

const char* LanguageCode(Language language) {
    return language == Language::English ? "en" : "zh";
}

const wchar_t* W(Text text, Language language) {
    thread_local std::wstring wide;
    const char* value = T(text, language);
    const int size = MultiByteToWideChar(CP_UTF8, 0, value, -1, nullptr, 0);
    if (size <= 1) return L"";
    wide.resize(static_cast<std::size_t>(size));
    MultiByteToWideChar(CP_UTF8, 0, value, -1, wide.data(), size);
    wide.resize(static_cast<std::size_t>(size - 1));
    return wide.c_str();
}

} // namespace xmv
