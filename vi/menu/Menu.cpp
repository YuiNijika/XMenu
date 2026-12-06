#include "menu/Menu.hpp"

#include "core/Ipc.hpp"
#include "core/UpdateChecker.hpp"

#include <XBase/Json.h>
#include <XBase/Log.h>
#include <XBase/Platform.h>
#include <XBase/VI.h>
#include <XBase/VIWebBridge.h>
#include <XBase/VIWebView.h>
#include <XBase/Version.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <utility>

namespace xmv {
namespace {

namespace Json = XBase::Json;

constexpr wchar_t kWindowClass[] = L"XMenuVI.MenuWindow";
constexpr UINT kShowMenuMessage = WM_APP + 3;
constexpr UINT kUnloadMessage = WM_APP + 2;
constexpr const char* kMenuVersion = "v0.1.3-rc";

constexpr const char* kHotkeys[] = {
    "M", "Insert", "Home", "Delete",
    "F1", "F2", "F3", "F4", "F5", "F6",
    "F7", "F8", "F9", "F10", "F11", "F12",
};

constexpr std::size_t kHotkeyCount = sizeof(kHotkeys) / sizeof(kHotkeys[0]);

UINT VirtualKeyFromName(const std::string& name) {
    if (name == "M") return 'M';
    if (name == "Insert") return VK_INSERT;
    if (name == "Home") return VK_HOME;
    if (name == "Delete") return VK_DELETE;
    if (name.size() >= 2 && name[0] == 'F') {
        const int index = std::atoi(name.c_str() + 1);
        if (index >= 1 && index <= 12) return VK_F1 + static_cast<UINT>(index - 1);
    }
    return 'M';
}

bool IsPressed(UINT key) {
    return (GetAsyncKeyState(static_cast<int>(key)) & 0x8000) != 0;
}

int ScaleForWindow(HWND window, int value) {
    const UINT dpi = window ? GetDpiForWindow(window) : USER_DEFAULT_SCREEN_DPI;
    return MulDiv(value, static_cast<int>(dpi), USER_DEFAULT_SCREEN_DPI);
}

std::string EnvironmentDirectory(const wchar_t* name) {
    if (!name || !name[0]) return {};
    wchar_t buffer[32768]{};
    const DWORD length = GetEnvironmentVariableW(
        name, buffer, static_cast<DWORD>(std::size(buffer)));
    if (length == 0 || length >= std::size(buffer)) return {};
    std::string value = XBase::Platform::WideToUtf8(
        std::wstring(buffer, length));
    if (!value.empty() && value.back() != '\\' && value.back() != '/') {
        value += '\\';
    }
    return value;
}

std::string ResolvePageDirectory() {
    const std::string modulePage =
        XBase::Platform::ModDirectory("XMenu");
    const std::string victoryGame = EnvironmentDirectory(L"VICTORY_GAME_DIR");
    const std::string candidates[] = {
        modulePage,
        XBase::Platform::GameDirectory() + "XBase\\Mods\\XMenu\\",
        victoryGame.empty() ? std::string() : victoryGame + "XBase\\Mods\\XMenu\\",
    };
    for (const std::string& candidate : candidates) {
        if (!candidate.empty() &&
            XBase::Platform::FileExists(candidate + "ui.html")) {
            return candidate;
        }
    }
    return modulePage;
}

void PlaceWindow(
    HWND window,
    HWND game,
    int width,
    int height,
    bool useSaved,
    int savedX,
    int savedY) {
    RECT gameBounds{};
    if (!GetWindowRect(game, &gameBounds)) {
        gameBounds = {0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN)};
    }

    MONITORINFO monitor{sizeof(MONITORINFO)};
    if (!GetMonitorInfoW(MonitorFromWindow(game, MONITOR_DEFAULTTONEAREST), &monitor)) {
        monitor.rcWork = gameBounds;
    }
    const RECT& work = monitor.rcWork;
    int x = (gameBounds.left + gameBounds.right - width) / 2;
    int y = (gameBounds.top + gameBounds.bottom - height) / 2;
    if (useSaved) {
        x = savedX;
        y = savedY;
    }
    x = std::clamp(x, static_cast<int>(work.left),
        (std::max)(static_cast<int>(work.left), static_cast<int>(work.right) - width));
    y = std::clamp(y, static_cast<int>(work.top),
        (std::max)(static_cast<int>(work.top), static_cast<int>(work.bottom) - height));
    SetWindowPos(window, HWND_TOPMOST, x, y, width, height, SWP_NOACTIVATE);
}

Json::Value ConfigJson(const Config& config) {
    Json::Value result;
    result.Set("lang", config.language);
    result.Set("fallbackLanguage", "zh");
    result.Set("hotkey", config.hotkey);
    result.Set("width", config.width);
    result.Set("height", config.height);
    result.Set("stackTrace", config.stackTrace);
    result.Set("allowUnknownProfile", config.allowUnknownProfile);
    result.Set("configPath", ConfigPath());
    result.Set("logPath", LogPath());
    return result;
}

} // namespace

Menu::Menu(HINSTANCE instance, Config config)
    : instance_(instance), config_(std::move(config)) {}

Menu::~Menu() {
    unloadRequested_.store(true, std::memory_order_release);
    if (probeThread_.joinable()) probeThread_.join();
    UpdateChecker::Shutdown();
    XBase::VIWebBridge::Shutdown();
    XBase::VIWebView::Shutdown();
    if (window_ && IsWindow(window_)) {
        DestroyWindow(window_);
        window_ = nullptr;
    }
    if (classRegistered_) {
        UnregisterClassW(kWindowClass, instance_);
        classRegistered_ = false;
    }
}

void Menu::SetSession(ipc::Session* session) {
    session_ = session;
}

void Menu::RequestUnload() {
    unloadRequested_.store(true, std::memory_order_release);
}

bool Menu::UnloadRequested() const {
    return unloadRequested_.load(std::memory_order_acquire);
}

LRESULT CALLBACK Menu::WindowProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    if (message == WM_NCCREATE) {
        const auto* create = reinterpret_cast<const CREATESTRUCTW*>(lparam);
        SetWindowLongPtrW(window, GWLP_USERDATA,
            reinterpret_cast<LONG_PTR>(create->lpCreateParams));
    }
    auto* menu = reinterpret_cast<Menu*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    return menu ? menu->HandleMessage(window, message, wparam, lparam)
                : DefWindowProcW(window, message, wparam, lparam);
}

LRESULT Menu::HandleMessage(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    if (message == kUnloadMessage) {
        RequestUnload();
        return 0;
    }
    if (message == kShowMenuMessage) {
        ShowMenu(game_);
        return 0;
    }
    if (message == WM_CLOSE) {
        HideMenu();
        return 0;
    }
    if (message == WM_ERASEBKGND) {
        HDC device = reinterpret_cast<HDC>(wparam);
        RECT client{};
        GetClientRect(window, &client);
        const HBRUSH brush = CreateSolidBrush(RGB(14, 15, 19));
        FillRect(device, &client, brush);
        DeleteObject(brush);
        return 1;
    }
    if (message == WM_SIZE) {
        if (wparam != SIZE_MINIMIZED) {
            XBase::VIWebView::Process();
        }
        return 0;
    }
    if (message == WM_SYSCOMMAND && (wparam & 0xfff0) == SC_KEYMENU) return 0;
    return DefWindowProcW(window, message, wparam, lparam);
}

bool Menu::Initialize(HWND game) {
    game_ = game;
    const UINT dpi = GetDpiForWindow(game);
    dpiScale_ = static_cast<float>(dpi) / USER_DEFAULT_SCREEN_DPI;
    if (dpiScale_ <= 0.0f) dpiScale_ = 1.0f;

    WNDCLASSW windowClass{};
    windowClass.lpfnWndProc = &Menu::WindowProc;
    windowClass.hInstance = instance_;
    windowClass.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    windowClass.lpszClassName = kWindowClass;
    classRegistered_ = RegisterClassW(&windowClass) != 0;
    if (!classRegistered_ && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        XBase::Log::Error("VI: 菜单窗口类注册失败");
        return false;
    }

    const int width = ScaleForWindow(game, config_.width);
    const int height = ScaleForWindow(game, config_.height);
    const bool useSaved = config_.x != 0 || config_.y != 0;
    window_ = CreateWindowExW(
        WS_EX_TOOLWINDOW | WS_EX_TOPMOST,
        kWindowClass,
        L"XMenu · GTA VI",
        WS_POPUP | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
        config_.x, config_.y, width, height,
        game, nullptr, instance_, this);
    if (!window_) {
        XBase::Log::Error("VI: 菜单宿主窗口创建失败");
        return false;
    }
    PlaceWindow(window_, game_, width, height, useSaved, config_.x, config_.y);
    RECT placed{};
    if (GetWindowRect(window_, &placed)) {
        config_.x = placed.left;
        config_.y = placed.top;
    }

    const std::string pageDirectory = ResolvePageDirectory();
    if (!XBase::Platform::FileExists(pageDirectory + "ui.html")) {
        XBase::Log::Warn("VI: 未找到 React 页面 " + pageDirectory + "ui.html");
    } else {
        XBase::Log::Info("VI: 使用 React 页面目录 " + pageDirectory);
    }

    UpdateChecker::Start(kMenuVersion);
    RegisterBridgeMethods();
    XBase::VIWebBridge::Install();
    if (!XBase::VIWebView::Initialize(window_, pageDirectory, "ui.html")) {
        XBase::Log::Error(std::string("VI: WebView2 初始化失败：") +
            XBase::VIWebView::LastError());
        return false;
    }

    XBase::VIWebView::SetVisible(false);
    StartNativeProbe(false);
    XBase::Log::Info("VI: WebView2 菜单宿主已初始化（React UI）");
    return true;
}

void Menu::Run(HWND game) {
    game_ = game;
    XBase::Log::Info("VI: 菜单线程已启动");

    const UINT hotkey = HotkeyVirtualKey();
    bool previousHotkey = IsPressed(hotkey);
    bool previousEscape = IsPressed(VK_ESCAPE);

    while (!UnloadRequested()) {
        const DWORD timeout = visible_ ? 16 : 40;
        MsgWaitForMultipleObjects(0, nullptr, FALSE, timeout, QS_ALLINPUT);

        MSG message{};
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
            if (message.message == WM_QUIT) return;
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
        if (UnloadRequested()) break;
        if (!IsWindow(game)) {
            XBase::Log::Warn("VI: 游戏窗口已销毁，菜单线程退出");
            break;
        }

        XBase::VI::Refresh();
        XBase::VIWebView::Process();

        const bool hotkeyDown = IsPressed(hotkey);
        const bool escapeDown = IsPressed(VK_ESCAPE);
        const bool hotkeyPressed = hotkeyDown && !previousHotkey;
        const bool escapePressed = escapeDown && !previousEscape;
        previousHotkey = hotkeyDown;
        previousEscape = escapeDown;

        const HWND foreground = GetForegroundWindow();
        const bool menuForeground = foreground == window_;
        const bool gameForeground = foreground == game_;

        if (!visible_) {
            if (hotkeyPressed && gameForeground && !IsIconic(game)) {
                ShowMenu(game);
            }
            continue;
        }

        if ((hotkeyPressed && (menuForeground || gameForeground))
            || (escapePressed && menuForeground)) {
            HideMenu();
            continue;
        }
        if (!menuForeground && !gameForeground) {
            HideMenu();
            continue;
        }
    }

    HideMenu();
    XBase::Log::Info("VI: 菜单线程已退出");
}

UINT Menu::HotkeyVirtualKey() const {
    return VirtualKeyFromName(config_.hotkey);
}

void Menu::ShowMenu(HWND game) {
    if (!window_ || !IsWindow(window_)) return;
    if (game) game_ = game;

    const int width = ScaleForWindow(window_, config_.width);
    const int height = ScaleForWindow(window_, config_.height);
    PlaceWindow(window_, game_, width, height, true, config_.x, config_.y);
    ShowWindow(window_, SW_SHOW);
    SetWindowPos(window_, HWND_TOPMOST, 0, 0, 0, 0,
        SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
    SetForegroundWindow(window_);
    SetActiveWindow(window_);
    SetFocus(window_);
    visible_ = true;
    XBase::VIWebView::SetVisible(true);
    XBase::VIWebView::Process();
    if (session_) InterlockedExchange(&session_->menuVisible, 1);
    XBase::Log::Info("VI: React 菜单已显示");
}

void Menu::HideMenu() {
    if (!window_ || !IsWindow(window_)) return;
    if (!visible_) return;
    visible_ = false;
    XBase::VIWebView::SetVisible(false);
    ShowWindow(window_, SW_HIDE);
    if (session_) InterlockedExchange(&session_->menuVisible, 0);
    SaveConfig();
    XBase::Log::Info("VI: React 菜单已隐藏");
}

void Menu::RegisterBridgeMethods() {
    XBase::VIWebBridge::RegisterMethod("menu.info",
        [this](const XBase::Json::Value&) {
            XBase::Json::Value result;
            result.Set("version", std::string(kMenuVersion));
            result.Set("xbaseVersion", std::string(XBase::GetVersionString()));
            result.Set("author", std::string("鼠子(YuiNijika)"));
            result.Set("ui", std::string("react"));
            result.Set("lang", config_.language);
            result.Set("fallbackLanguage", std::string("zh"));
            result.Set("url", std::string("https://github.com/YuiNijika/XMenu"));
            result.Set("game", std::string("vi"));
            result.Set("gameName", std::string("GTA VI"));
            return result;
        });

    XBase::VIWebBridge::RegisterMethod("menu.panelRect",
        [this](const XBase::Json::Value&) {
            RECT bounds{};
            if (window_ && GetWindowRect(window_, &bounds)) {
                XBase::Json::Value result;
                result.Set("x", static_cast<int>(bounds.left));
                result.Set("y", static_cast<int>(bounds.top));
                result.Set("width", static_cast<int>(bounds.right - bounds.left));
                result.Set("height", static_cast<int>(bounds.bottom - bounds.top));
                return result;
            }
            XBase::Json::Value result;
            result.Set("x", 0);
            result.Set("y", 0);
            result.Set("width", config_.width);
            result.Set("height", config_.height);
            return result;
        });

    XBase::VIWebBridge::RegisterMethod("menu.setPanelSize",
        [this](const XBase::Json::Value& params) {
            const int width = std::clamp(params["width"].AsInt(config_.width), 640, 1920);
            const int height = std::clamp(params["height"].AsInt(config_.height), 480, 1440);
            config_.width = width;
            config_.height = height;
            if (window_) {
                SetWindowPos(window_, HWND_TOPMOST, 0, 0,
                    ScaleForWindow(window_, width), ScaleForWindow(window_, height),
                    SWP_NOMOVE | SWP_NOACTIVATE);
                XBase::VIWebView::Process();
            }
            return XBase::Json::Value(true);
        });

    XBase::VIWebBridge::RegisterMethod("menu.setPanelPos",
        [this](const XBase::Json::Value& params) {
            const int x = params["x"].AsInt(0);
            const int y = params["y"].AsInt(0);
            config_.x = x;
            config_.y = y;
            if (window_) {
                SetWindowPos(window_, HWND_TOPMOST, x, y, 0, 0,
                    SWP_NOSIZE | SWP_NOACTIVATE);
            }
            return XBase::Json::Value(true);
        });

    XBase::VIWebBridge::RegisterMethod("menu.setPage",
        [this](const XBase::Json::Value& params) {
            const std::string page = params["page"].AsString();
            if (!page.empty()) config_.lastPage = page;
            return XBase::Json::Value(true);
        });

    XBase::VIWebBridge::RegisterMethod("menu.hide",
        [this](const XBase::Json::Value&) {
            HideMenu();
            return XBase::Json::Value(true);
        });
    XBase::VIWebBridge::RegisterMethod("menu.close",
        [this](const XBase::Json::Value&) {
            HideMenu();
            return XBase::Json::Value(true);
        });

    XBase::VIWebBridge::RegisterMethod("settings.windowModeGet",
        [](const XBase::Json::Value&) {
            XBase::Json::Value result;
            result.Set("current", 1);
            result.Set("pending", 1);
            result.Set("restartRequired", false);
            return result;
        });
    XBase::VIWebBridge::RegisterMethod("settings.windowMode",
        [](const XBase::Json::Value&) {
            XBase::Json::Value result;
            result.Set("current", 1);
            result.Set("pending", 1);
            result.Set("restartRequired", false);
            return result;
        });
    XBase::VIWebBridge::RegisterMethod("settings.appearance",
        [](const XBase::Json::Value&) {
            XBase::Json::Value languages;
            for (const auto& entry : {
                     std::pair<const char*, const char*>("zh", "简体中文"),
                     std::pair<const char*, const char*>("en", "English"),
                 }) {
                XBase::Json::Value item;
                item.Set("code", std::string(entry.first));
                item.Set("name", std::string(entry.second));
                languages.Push(item);
            }
            XBase::Json::Value result;
            result.Set("languages", languages);
            return result;
        });
    XBase::VIWebBridge::RegisterMethod("settings.setLanguage",
        [this](const XBase::Json::Value& params) {
            const std::string code = params["code"].AsString("zh");
            config_.language = code == "en" ? "en" : "zh";
            SaveConfig();
            XBase::Json::Value payload;
            payload.Set("lang", config_.language);
            XBase::VIWebBridge::Emit("i18n.changed", payload);
            XBase::Json::Value result;
            result.Set("language", config_.language);
            return result;
        });
    XBase::VIWebBridge::RegisterMethod("settings.state",
        [this](const XBase::Json::Value&) {
            return ConfigJson(config_);
        });
    XBase::VIWebBridge::RegisterMethod("settings.save",
        [this](const XBase::Json::Value& params) {
            if (!params["lang"].IsNull()) {
                const std::string code = params["lang"].AsString(config_.language);
                config_.language = code == "en" ? "en" : "zh";
            }
            if (!params["hotkey"].IsNull()) {
                const std::string key = params["hotkey"].AsString(config_.hotkey);
                for (const char* candidate : kHotkeys) {
                    if (key == candidate) {
                        config_.hotkey = key;
                        break;
                    }
                }
            }
            if (!params["stackTrace"].IsNull()) {
                config_.stackTrace = params["stackTrace"].AsBool(config_.stackTrace);
                XBase::Log::SetStackTraceEnabled(config_.stackTrace);
            }
            if (!params["allowUnknownProfile"].IsNull()) {
                config_.allowUnknownProfile =
                    params["allowUnknownProfile"].AsBool(config_.allowUnknownProfile);
            }
            SaveConfig();
            return XBase::Json::Value(true);
        });
    XBase::VIWebBridge::RegisterMethod("settings.setHotkey",
        [this](const XBase::Json::Value& params) {
            const std::string key = params["hotkey"].AsString();
            for (const char* candidate : kHotkeys) {
                if (key == candidate) {
                    config_.hotkey = key;
                    SaveConfig();
                    return XBase::Json::Value(true);
                }
            }
            return XBase::Json::Value(false);
        });
    XBase::VIWebBridge::RegisterMethod("settings.setStackTrace",
        [this](const XBase::Json::Value& params) {
            config_.stackTrace = params["enabled"].AsBool(true);
            XBase::Log::SetStackTraceEnabled(config_.stackTrace);
            SaveConfig();
            return XBase::Json::Value(config_.stackTrace);
        });

    XBase::VIWebBridge::RegisterMethod("update.status",
        [](const XBase::Json::Value&) {
            const UpdateChecker::Info info = UpdateChecker::Get();
            XBase::Json::Value result;
            result.Set("checking", info.checking);
            result.Set("available", info.available);
            result.Set("prompt", info.prompt);
            result.Set("currentVersion", info.currentVersion);
            result.Set("latestVersion", info.latestVersion);
            result.Set("releaseUrl", info.releaseUrl);
            result.Set("source", info.source);
            result.Set("status", info.status);
            return result;
        });
    XBase::VIWebBridge::RegisterMethod("update.check",
        [](const XBase::Json::Value&) {
            UpdateChecker::Refresh();
            return XBase::Json::Value(true);
        });
    XBase::VIWebBridge::RegisterMethod("update.skip",
        [](const XBase::Json::Value&) {
            return XBase::Json::Value(UpdateChecker::SkipCurrentVersion());
        });
    XBase::VIWebBridge::RegisterMethod("update.later",
        [](const XBase::Json::Value& params) {
            return XBase::Json::Value(
                UpdateChecker::SnoozeHours(params["hours"].AsInt(24)));
        });

    XBase::VIWebBridge::RegisterMethod("vi.runtime.reinitialize",
        [this](const XBase::Json::Value&) {
            if (probeRunning_.load(std::memory_order_acquire)) {
                return XBase::Json::Value(false);
            }
            StartNativeProbe(true);
            return XBase::Json::Value(true);
        });
}

void Menu::StartNativeProbe(bool reinitialize) {
    bool expected = false;
    if (!probeRunning_.compare_exchange_strong(expected, true,
            std::memory_order_acq_rel)) {
        return;
    }
    if (probeThread_.joinable()) probeThread_.join();
    {
        std::lock_guard lock(probeMutex_);
        probeMessage_ = "正在初始化 Native 能力";
    }
    probeSucceeded_ = false;
    if (session_) InterlockedExchange(&session_->nativeReady, 0);

    const bool allowUnknownProfile = config_.allowUnknownProfile;
    const bool playerGod = config_.playerGod;
    const bool vehicleGod = config_.vehicleGod;
    const bool infiniteAmmo = config_.infiniteAmmo;
    const bool wantedFrozen = config_.wantedFrozen;
    const int wantedLevel = std::clamp(config_.wantedLevel, 0, 6);
    const bool clockPaused = config_.clockPaused;
    const int weaponIndex = (std::max)(0, config_.weaponIndex);
    const std::uint32_t weaponHash = weaponIndex == 13 ? 0xD1882243u : 0x63701876u;

    probeThread_ = std::thread([this, reinitialize, allowUnknownProfile,
        playerGod, vehicleGod, infiniteAmmo, wantedFrozen, wantedLevel,
        clockPaused, weaponHash] {
        if (reinitialize && XBase::VI::IsReady()) {
            if (!XBase::VI::Shutdown()) {
                {
                    std::lock_guard lock(probeMutex_);
                    probeMessage_ = "Native 无法安全停止";
                }
                probeRunning_.store(false, std::memory_order_release);
                return;
            }
        }

        // 注入通常发生在游戏主映像加载完成之前。先在 exe 上探测会误判版本，
        // 只能靠手动“重新初始化”，所以启动时先等已知版本映像出现。
        if (!allowUnknownProfile && !XBase::VI::GameImageReady()) {
            constexpr ULONGLONG kImageWaitMs = 60000;
            constexpr DWORD kImagePollMs = 250;
            XBase::Log::Info("VI: 等待游戏主映像加载后再初始化 Native");
            {
                std::lock_guard lock(probeMutex_);
                probeMessage_ = "正在等待游戏主映像加载";
            }
            const ULONGLONG deadline = GetTickCount64() + kImageWaitMs;
            while (!UnloadRequested() && GetTickCount64() < deadline) {
                Sleep(kImagePollMs);
                if (XBase::VI::GameImageReady()) break;
            }
            if (UnloadRequested()) {
                probeRunning_.store(false, std::memory_order_release);
                return;
            }
        }

        const bool ok = XBase::VI::Initialize(allowUnknownProfile);
        if (ok && playerGod) {
            XBase::VI::SetPlayerInvincible(true);
        }
        if (ok && vehicleGod) {
            XBase::VI::SetVehicleInvincible(true);
        }
        if (ok && infiniteAmmo) {
            XBase::VI::SetPlayerInfiniteAmmo(true, weaponHash);
        }
        if (ok && wantedFrozen) {
            XBase::VI::FreezeWantedLevel(true, wantedLevel);
        }
        if (ok && clockPaused) {
            XBase::VI::PauseClock(true);
        }

        const XBase::VI::RuntimeInfo info = XBase::VI::GetRuntimeInfo();
        std::string message = ok ? "Native 运行时已就绪" : XBase::VI::LastError();
        if (ok && info.status && info.status[0]) message = info.status;
        {
            std::lock_guard lock(probeMutex_);
            probeSucceeded_ = ok;
            probeMessage_ = message;
        }
        if (session_) {
            InterlockedExchange(&session_->nativeReady, ok ? 1 : 0);
            InterlockedExchange(&session_->nativeHandlers,
                static_cast<LONG>(info.handlerCount));
            const std::string profile = info.profile ? info.profile : "unknown";
            MultiByteToWideChar(CP_UTF8, 0, profile.c_str(), -1,
                session_->profile, 64);
            session_->profile[63] = L'\0';
        }
        probeRunning_.store(false, std::memory_order_release);
    });
}

void Menu::SaveConfig() {
    if (window_ && IsWindow(window_)) {
        RECT bounds{};
        if (GetWindowRect(window_, &bounds)) {
            config_.x = bounds.left;
            config_.y = bounds.top;
            const float scale = dpiScale_ > 0.0f ? dpiScale_ : 1.0f;
            config_.width = std::clamp(
                static_cast<int>(std::lround((bounds.right - bounds.left) / scale)),
                640, 1920);
            config_.height = std::clamp(
                static_cast<int>(std::lround((bounds.bottom - bounds.top) / scale)),
                480, 1440);
        }
    }
    if (!Save(config_)) {
        XBase::Log::Warn("VI: 配置保存失败");
    }
}

} // namespace xmv
