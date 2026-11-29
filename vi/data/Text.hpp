#pragma once

#include <string>
#include <string_view>

namespace xmv {

enum class Text {
    AppTitle,
    AppSubtitle,
    AppVersion,
    AppAuthor,
    AppDescription,

    NavSession,
    NavPlayer,
    NavVehicle,
    NavNative,
    NavSettings,
    NavLog,
    NavAbout,

    CommonOn,
    CommonOff,
    CommonApply,
    CommonSave,
    CommonSaved,
    CommonRefresh,
    CommonCopy,
    CommonCopied,
    CommonUnavailable,
    CommonUnknown,
    CommonNone,
    CommonYes,
    CommonNo,
    CommonHint,
    CommonEnabled,
    CommonDisabled,
    CommonWaiting,
    CommonReady,
    CommonFailed,
    CommonExperimental,

    SessionTitle,
    SessionPid,
    SessionModule,
    SessionProfile,
    SessionImageBase,
    SessionTimestamp,
    SessionImageSize,
    SessionHandlers,
    SessionHook,
    SessionNative,
    SessionReinit,
    SessionNote,
    SessionStatus,
    SessionLogFile,
    SessionConfigFile,

    PlayerTitle,
    PlayerGod,
    PlayerGodHint,
    PlayerStamina,
    PlayerWanted,
    PlayerSetWanted,
    PlayerClearWanted,
    PlayerTeleportWaypoint,
    PlayerTeleportVehicle,
    PlayerPed,
    PlayerPosition,
    PlayerReady,
    PlayerNotReady,
    PlayerActionQueued,
    PlayerHealthNote,

    VehicleTitle,
    VehicleGod,
    VehicleGodHint,
    VehicleTeleportWaypoint,
    VehicleCurrent,
    VehiclePosition,
    VehicleNone,
    VehicleNote,

    NativeTitle,
    NativeCount,
    NativeHash,
    NativeLookup,
    NativeFound,
    NativeMissing,
    NativeInvalid,
    NativeKnown,
    NativeBound,
    NativeNote,

    SettingsTitle,
    SettingsLanguage,
    SettingsTheme,
    SettingsThemeDark,
    SettingsThemeMidnight,
    SettingsHotkey,
    SettingsWidth,
    SettingsHeight,
    SettingsUnknown,
    SettingsStackTrace,
    SettingsSave,
    SettingsRestartHint,
    SettingsReloadNative,

    LogTitle,
    LogEmpty,
    LogNote,
    LogClearView,

    AboutTitle,
    AboutGithub,
    AboutSite,
    AboutCredits,
    AboutDisclaimer,
    AboutWarning,

    StatusRuntimeMissing,
    StatusActionQueued,
    StatusActionFailed,
    StatusConfigSaved,
    StatusInvalidInput,
    StatusNoWaypoint,
    StatusNativeRunning,
    StatusNativeStopped,
    StatusNativeInit,
    StatusUnloadBlocked,
    StatusAlreadyLoaded,
    StatusMenuShown,
    Count,
};

enum class Language {
    Chinese,
    English,
};

const char* T(Text text, Language language);
const char* LanguageName(Language language);
void SetLanguage(const std::string_view& code);
Language CurrentLanguage();
Language ParseLanguage(const std::string& code);
const char* LanguageCode(Language language);
const wchar_t* W(Text text, Language language);

} // namespace xmv
