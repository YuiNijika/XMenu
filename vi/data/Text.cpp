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
    {Text::AppVersion, "v0.1.0", "v0.1.0"},
    {Text::AppAuthor, "鼠子(YuiNijika)", "YuiNijika"},
    {Text::AppDescription, "沿用 XMenu 的界面与配置习惯，运行时能力由 XBase 统一封装。",
        "Uses the familiar XMenu layout and configuration, with runtime access encapsulated by XBase."},

    {Text::NavSession, "会话", "Session"},
    {Text::NavPlayer, "玩家", "Player"},
    {Text::NavVehicle, "载具", "Vehicle"},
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
    {Text::PlayerWanted, "通缉等级", "Wanted level"},
    {Text::PlayerSetWanted, "设置通缉等级", "Set wanted level"},
    {Text::PlayerClearWanted, "清除通缉", "Clear wanted level"},
    {Text::PlayerTeleportWaypoint, "传送到地图标点", "Teleport to waypoint"},
    {Text::PlayerTeleportVehicle, "载具一并传送", "Teleport vehicle too"},
    {Text::PlayerPed, "本地 Ped", "Local Ped"},
    {Text::PlayerPosition, "坐标", "Position"},
    {Text::PlayerReady, "本地玩家与 Native 已就绪", "Local player and Natives are ready"},
    {Text::PlayerNotReady, "等待进入游戏世界", "Waiting for the game world"},
    {Text::PlayerActionQueued, "动作已排入游戏脚本线程", "Action queued on the game thread"},
    {Text::PlayerHealthNote, "生命值直接读写需要私有结构偏移，本版不提供；无敌通过 Native 调用，作用域仅限本地角色。",
        "Direct health access needs private offsets and is intentionally omitted. Invincibility uses a local-player-only Native."},

    {Text::VehicleTitle, "载具", "Vehicle"},
    {Text::VehicleGod, "当前载具无敌", "Current vehicle invincible"},
    {Text::VehicleGodHint, "只作用于当前乘坐的载具；切换载具时会先还原上一辆，不会影响其他车辆。",
        "Applies only to the occupied vehicle and restores the previous one on switch."},
    {Text::VehicleTeleportWaypoint, "载具传送到地图标点", "Teleport vehicle to waypoint"},
    {Text::VehicleCurrent, "当前载具实体", "Current vehicle entity"},
    {Text::VehiclePosition, "载具坐标", "Vehicle position"},
    {Text::VehicleNone, "当前未乘坐载具", "Not in a vehicle"},
    {Text::VehicleNote, "维修、改装与车辆不翻需要额外且可验证的 Native；没有把握的版本不会开放。",
        "Repair, tuning and anti-roll need additional verified Natives; unsupported builds stay disabled."},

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
