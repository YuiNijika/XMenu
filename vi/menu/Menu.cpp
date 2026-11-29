#include "menu/Menu.hpp"

#include "core/Ipc.hpp"

#include <XBase/Log.h>
#include <XBase/Platform.h>
#include <XBase/VI.h>

#include <imgui.h>
#include <imgui_impl_dx11.h>
#include <imgui_impl_win32.h>

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <string_view>
#include <utility>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

namespace xmv {
namespace {

constexpr wchar_t kWindowClass[] = L"XMenuVI.MenuWindow";
constexpr UINT kShowMenuMessage = WM_APP + 3;
constexpr UINT kUnloadMessage = WM_APP + 2;

constexpr const char* kHotkeys[] = {
    "M", "Insert", "Home", "Delete",
    "F1", "F2", "F3", "F4", "F5", "F6",
    "F7", "F8", "F9", "F10", "F11", "F12",
};

constexpr const wchar_t* kHotkeyLabels[] = {
    L"M", L"Insert", L"Home", L"Delete",
    L"F1", L"F2", L"F3", L"F4", L"F5", L"F6",
    L"F7", L"F8", L"F9", L"F10", L"F11", L"F12",
};

constexpr std::size_t kHotkeyCount = sizeof(kHotkeys) / sizeof(kHotkeys[0]);

struct KnownNative {
    const char* name;
    std::uint64_t hash;
};

constexpr KnownNative kKnownNatives[] = {
    {"GET_PLAYER_PED", 0x2DFE46C8D8A0DAA1},
    {"SET_ENTITY_INVINCIBLE", 0x3BD903475A3C78C9},
    {"SET_PED_STAMINA_FULL_FRACTION", 0x76405DE098A97F2F},
    {"SET_PLAYER_WANTED_LEVEL", 0x88C97E5E37D82C5F},
    {"SET_MAX_WANTED_LEVEL", 0x11DC91E6D75B42D3},
    {"IS_WAYPOINT_ACTIVE", 0x3954A11BDFD4E440},
    {"GET_WAYPOINT_COORDS", 0x3C0878C4D64CF2F8},
    {"GET_VEHICLE_PED_IS_IN", 0xE5D157829F6B52FE},
    {"GET_ENTITY_COORDS", 0x6C660BB25792A0F9},
    {"SET_ENTITY_COORDS", 0x53E25C7ADC65CCAE},
};

const char* StateName(XBase::VI::RuntimeState state, Language language) {
    const bool en = language == Language::English;
    switch (state) {
    case XBase::VI::RuntimeState::Uninitialized:
        return en ? "not initialized" : "未初始化";
    case XBase::VI::RuntimeState::Probing:
        return en ? "probing" : "探测中";
    case XBase::VI::RuntimeState::Ready:
        return en ? "ready" : "已就绪";
    case XBase::VI::RuntimeState::ProfileMismatch:
        return en ? "profile mismatch" : "版本档不匹配";
    case XBase::VI::RuntimeState::PatternMismatch:
        return en ? "signature mismatch" : "特征码不匹配";
    case XBase::VI::RuntimeState::HookFailed:
        return en ? "hook failed" : "Hook 失败";
    case XBase::VI::RuntimeState::Shutdown:
        return en ? "stopped" : "已停止";
    default:
        return en ? "unknown" : "未知";
    }
}

std::string FormatAddress(std::uintptr_t value) {
    char buffer[32]{};
    std::snprintf(buffer, sizeof(buffer), "0x%llX",
        static_cast<unsigned long long>(value));
    return buffer;
}

std::string FormatHash(std::uint64_t value) {
    char buffer[32]{};
    std::snprintf(buffer, sizeof(buffer), "0x%016llX",
        static_cast<unsigned long long>(value));
    return buffer;
}

std::string FormatEntity(const XBase::VI::Entity& entity) {
    if (!entity.IsValid()) return "-";
    char buffer[64]{};
    std::snprintf(buffer, sizeof(buffer), "%016llX:%016llX",
        static_cast<unsigned long long>(entity.high),
        static_cast<unsigned long long>(entity.low));
    return buffer;
}

std::string FormatVector(const XBase::VI::Vector3& value) {
    char buffer[96]{};
    std::snprintf(buffer, sizeof(buffer), "%.2f, %.2f, %.2f",
        value.x, value.y, value.z);
    return buffer;
}

int HotkeyIndex(const std::string& hotkey) {
    for (std::size_t index = 0; index < kHotkeyCount; ++index) {
        if (hotkey == kHotkeys[index]) return static_cast<int>(index);
    }
    return 0;
}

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

void CenterOnGame(HWND window, HWND game, int width, int height) {
    RECT bounds{};
    if (!GetWindowRect(game, &bounds)) {
        const int x = (GetSystemMetrics(SM_CXSCREEN) - width) / 2;
        const int y = (GetSystemMetrics(SM_CYSCREEN) - height) / 2;
        SetWindowPos(window, HWND_TOPMOST, x, y, width, height,
            SWP_SHOWWINDOW | SWP_NOACTIVATE);
        return;
    }

    MONITORINFO monitor{sizeof(MONITORINFO)};
    if (!GetMonitorInfoW(MonitorFromWindow(game, MONITOR_DEFAULTTONEAREST), &monitor)) {
        monitor.rcWork = bounds;
    }
    const RECT& work = monitor.rcWork;
    const int left = static_cast<int>(work.left);
    const int top = static_cast<int>(work.top);
    const int right = static_cast<int>(work.right);
    const int bottom = static_cast<int>(work.bottom);
    const int centeredX = static_cast<int>((bounds.left + bounds.right - width) / 2);
    const int centeredY = static_cast<int>((bounds.top + bounds.bottom - height) / 2);
    const int x = std::clamp(centeredX, left, (std::max)(left, right - width));
    const int y = std::clamp(centeredY, top, (std::max)(top, bottom - height));
    SetWindowPos(window, HWND_TOPMOST, x, y, width, height,
        SWP_SHOWWINDOW | SWP_NOACTIVATE);
}

} // namespace

Menu::Menu(HINSTANCE instance, Config config)
    : instance_(instance), config_(std::move(config)) {
    language_ = ParseLanguage(config_.language);
    SetLanguage(LanguageCode(language_));
    hotkeyIndex_ = HotkeyIndex(config_.hotkey);
    if (config_.lastPage == "player") page_ = 1;
    else if (config_.lastPage == "vehicle") page_ = 2;
    else if (config_.lastPage == "native") page_ = 3;
    else if (config_.lastPage == "settings") page_ = 4;
    else if (config_.lastPage == "log") page_ = 5;
    else if (config_.lastPage == "about") page_ = 6;
}

Menu::~Menu() {
    unloadRequested_.store(true, std::memory_order_release);
    if (probeThread_.joinable()) probeThread_.join();
    if (dx11Ready_) ImGui_ImplDX11_Shutdown();
    if (win32Ready_) ImGui_ImplWin32_Shutdown();
    if (context_) ImGui::DestroyContext(context_);
    if (deviceContext_) deviceContext_->ClearState();
    if (window_) DestroyWindow(window_);
    if (classRegistered_) UnregisterClassW(kWindowClass, instance_);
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
    if (message == WM_NCHITTEST) {
        const LRESULT hit = DefWindowProcW(window, message, wparam, lparam);
        if (hit != HTCLIENT) return hit;
        POINT point{
            static_cast<short>(LOWORD(lparam)),
            static_cast<short>(HIWORD(lparam)),
        };
        if (!ScreenToClient(window, &point)) return hit;
        const int dragHeight = MulDiv(48, static_cast<int>(GetDpiForWindow(window)),
            USER_DEFAULT_SCREEN_DPI);
        if (point.y >= 0 && point.y < dragHeight) return HTCAPTION;
        return hit;
    }
    if (message == WM_SYSCOMMAND && (wparam & 0xfff0) == SC_KEYMENU) return 0;
    if (ImGui::GetCurrentContext() &&
        ImGui_ImplWin32_WndProcHandler(window, message, wparam, lparam)) {
        return 1;
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

bool Menu::Initialize(HWND game) {
    game_ = game;
    dpiScale_ = static_cast<float>(GetDpiForWindow(game)) / USER_DEFAULT_SCREEN_DPI;
    if (!std::isfinite(dpiScale_) || dpiScale_ <= 0.0f) dpiScale_ = 1.0f;

    WNDCLASSW windowClass{};
    windowClass.lpfnWndProc = &Menu::WindowProc;
    windowClass.hInstance = instance_;
    windowClass.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    windowClass.lpszClassName = kWindowClass;
    classRegistered_ = RegisterClassW(&windowClass) != 0;
    if (!classRegistered_) {
        XBase::Log::Error("VI: 菜单窗口类注册失败");
        return false;
    }

    const int width = MulDiv(config_.width, static_cast<int>(GetDpiForWindow(game)),
        USER_DEFAULT_SCREEN_DPI);
    const int height = MulDiv(config_.height, static_cast<int>(GetDpiForWindow(game)),
        USER_DEFAULT_SCREEN_DPI);
    window_ = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST, kWindowClass,
        W(Text::AppTitle, language_), WS_POPUP, config_.x, config_.y,
        width, height, game, nullptr, instance_, this);
    if (!window_) {
        XBase::Log::Error("VI: 菜单窗口创建失败");
        return false;
    }

    DXGI_SWAP_CHAIN_DESC description{};
    description.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    description.SampleDesc.Count = 1;
    description.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    description.BufferCount = 1;
    description.OutputWindow = window_;
    description.Windowed = TRUE;
    description.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    HRESULT result = CreateDevice(D3D_DRIVER_TYPE_HARDWARE, description);
    if (FAILED(result)) result = CreateDevice(D3D_DRIVER_TYPE_WARP, description);
    if (FAILED(result)) {
        XBase::Log::Error("VI: D3D11 设备创建失败");
        return false;
    }

    Microsoft::WRL::ComPtr<ID3D11Texture2D> buffer;
    if (FAILED(swapChain_->GetBuffer(0, IID_PPV_ARGS(&buffer))) ||
        FAILED(device_->CreateRenderTargetView(buffer.Get(), nullptr, &renderTarget_))) {
        XBase::Log::Error("VI: D3D11 渲染目标创建失败");
        return false;
    }
    Microsoft::WRL::ComPtr<IDXGIFactory> factory;
    if (SUCCEEDED(swapChain_->GetParent(IID_PPV_ARGS(&factory)))) {
        factory->MakeWindowAssociation(window_,
            DXGI_MWA_NO_ALT_ENTER | DXGI_MWA_NO_WINDOW_CHANGES);
    }

    if (!InitializeImGui()) return false;
    XBase::Log::Info("VI: 菜单窗口与 D3D11 后端已初始化");
    return true;
}

bool Menu::CreateDevice(D3D_DRIVER_TYPE driver, const DXGI_SWAP_CHAIN_DESC& description) {
    return SUCCEEDED(D3D11CreateDeviceAndSwapChain(nullptr, driver, nullptr, 0,
        nullptr, 0, D3D11_SDK_VERSION, &description,
        swapChain_.ReleaseAndGetAddressOf(),
        device_.ReleaseAndGetAddressOf(), nullptr,
        deviceContext_.ReleaseAndGetAddressOf()));
}

bool Menu::InitializeImGui() {
    IMGUI_CHECKVERSION();
    context_ = ImGui::CreateContext();
    if (!context_) return false;

    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    wchar_t windowsDirectory[MAX_PATH]{};
    const UINT length = GetWindowsDirectoryW(windowsDirectory, MAX_PATH);
    if (length > 0 && length < MAX_PATH) {
        ImFontConfig fontConfig{};
        fontConfig.Flags |= ImFontFlags_NoLoadError;
        fontConfig.OversampleH = 2;
        fontConfig.OversampleV = 2;
        for (const wchar_t* file : {L"msyh.ttc", L"msyhbd.ttc", L"simhei.ttf", L"simsun.ttc"}) {
            std::wstring path = std::wstring(windowsDirectory) + L"\\Fonts\\" + file;
            if (io.Fonts->AddFontFromFileTTF(XBase::Platform::WideToUtf8(path).c_str(),
                    18.0f, &fontConfig, io.Fonts->GetGlyphRangesChineseFull())) {
                fontAvailable_ = true;
                XBase::Log::Info(std::string("VI: 已加载菜单字体 ") +
                    XBase::Platform::WideToUtf8(file));
                break;
            }
        }
    }
    if (!fontAvailable_) {
        XBase::Log::Warn("VI: 未找到中文字体，界面可能显示为方块");
    }

    ApplyTheme(config_.theme);
    win32Ready_ = ImGui_ImplWin32_Init(window_);
    dx11Ready_ = win32Ready_ &&
        ImGui_ImplDX11_Init(device_.Get(), deviceContext_.Get());
    if (!dx11Ready_) {
        XBase::Log::Error("VI: ImGui D3D11 后端初始化失败");
        return false;
    }
    StartNativeProbe(false);
    return true;
}

void Menu::ApplyTheme(int theme) {
    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowPadding = ImVec2(18, 16);
    style.FramePadding = ImVec2(10, 7);
    style.ItemSpacing = ImVec2(10, 10);
    style.ItemInnerSpacing = ImVec2(8, 6);
    style.FrameRounding = 6.0f;
    style.WindowRounding = 10.0f;
    style.ChildRounding = 8.0f;
    style.PopupRounding = 6.0f;
    style.ScrollbarRounding = 8.0f;
    style.GrabRounding = 5.0f;
    style.WindowBorderSize = 0.0f;
    style.ChildBorderSize = 1.0f;
    style.FrameBorderSize = 0.0f;
    style.FontSizeBase = 18.0f;
    style.FontScaleDpi = dpiScale_;

    if (theme == 1) {
        style.Colors[ImGuiCol_WindowBg] = ImVec4(0.043f, 0.071f, 0.110f, 1.0f);
        style.Colors[ImGuiCol_ChildBg] = ImVec4(0.055f, 0.090f, 0.137f, 1.0f);
        style.Colors[ImGuiCol_PopupBg] = ImVec4(0.055f, 0.090f, 0.137f, 0.98f);
        style.Colors[ImGuiCol_Header] = ImVec4(0.12f, 0.32f, 0.50f, 1.0f);
        style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.17f, 0.42f, 0.63f, 1.0f);
        style.Colors[ImGuiCol_Button] = ImVec4(0.09f, 0.25f, 0.40f, 1.0f);
        style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.14f, 0.36f, 0.54f, 1.0f);
        style.Colors[ImGuiCol_ButtonActive] = ImVec4(0.20f, 0.48f, 0.70f, 1.0f);
        style.Colors[ImGuiCol_SliderGrab] = ImVec4(0.35f, 0.72f, 0.95f, 1.0f);
        style.Colors[ImGuiCol_SliderGrabActive] = ImVec4(0.52f, 0.82f, 1.0f, 1.0f);
    } else {
        style.Colors[ImGuiCol_WindowBg] = ImVec4(0.071f, 0.078f, 0.094f, 1.0f);
        style.Colors[ImGuiCol_ChildBg] = ImVec4(0.093f, 0.101f, 0.122f, 1.0f);
        style.Colors[ImGuiCol_PopupBg] = ImVec4(0.093f, 0.101f, 0.122f, 0.98f);
        style.Colors[ImGuiCol_Header] = ImVec4(0.25f, 0.21f, 0.33f, 1.0f);
        style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.34f, 0.26f, 0.46f, 1.0f);
        style.Colors[ImGuiCol_Button] = ImVec4(0.22f, 0.18f, 0.30f, 1.0f);
        style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.32f, 0.25f, 0.44f, 1.0f);
        style.Colors[ImGuiCol_ButtonActive] = ImVec4(0.42f, 0.31f, 0.58f, 1.0f);
        style.Colors[ImGuiCol_SliderGrab] = ImVec4(0.64f, 0.50f, 0.86f, 1.0f);
        style.Colors[ImGuiCol_SliderGrabActive] = ImVec4(0.78f, 0.64f, 1.0f, 1.0f);
    }
    style.Colors[ImGuiCol_Text] = ImVec4(0.92f, 0.93f, 0.96f, 1.0f);
    style.Colors[ImGuiCol_TextDisabled] = ImVec4(0.56f, 0.59f, 0.66f, 1.0f);
    style.Colors[ImGuiCol_Separator] = ImVec4(0.22f, 0.24f, 0.30f, 0.8f);
    style.Colors[ImGuiCol_FrameBg] = ImVec4(0.13f, 0.14f, 0.18f, 1.0f);
    style.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.18f, 0.19f, 0.25f, 1.0f);
    style.Colors[ImGuiCol_CheckMark] = ImVec4(0.71f, 0.58f, 0.96f, 1.0f);
}

void Menu::Run(HWND game) {
    game_ = game;
    XBase::Log::Info("VI: 菜单线程已启动");
    const UINT hotkey = HotkeyVirtualKey();
    bool previousHotkey = IsPressed(hotkey);
    bool previousEscape = IsPressed(VK_ESCAPE);

    while (!UnloadRequested()) {
        const bool visible = IsWindowVisible(window_) != FALSE;
        const DWORD timeout = visible ? 16 : 40;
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

        const bool hotkeyDown = IsPressed(hotkey);
        const bool escapeDown = IsPressed(VK_ESCAPE);
        const bool hotkeyPressed = hotkeyDown && !previousHotkey;
        const bool escapePressed = escapeDown && !previousEscape;
        previousHotkey = hotkeyDown;
        previousEscape = escapeDown;

        const HWND foreground = GetForegroundWindow();
        const bool menuForeground = foreground == window_;
        const bool gameForeground = foreground == game;

        if (!visible) {
            if (hotkeyPressed && gameForeground && !IsIconic(game)) {
                ShowMenu(game);
            }
            continue;
        }

        if ((hotkeyPressed && (menuForeground || gameForeground)) ||
            (escapePressed && menuForeground)) {
            HideMenu();
            continue;
        }
        if (!menuForeground && !gameForeground) {
            HideMenu();
            continue;
        }
        if (!Draw()) {
            XBase::Log::Error("VI: 菜单渲染失败，菜单线程退出");
            break;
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
    const int width = MulDiv(config_.width, static_cast<int>(GetDpiForWindow(window_)),
        USER_DEFAULT_SCREEN_DPI);
    const int height = MulDiv(config_.height, static_cast<int>(GetDpiForWindow(window_)),
        USER_DEFAULT_SCREEN_DPI);
    CenterOnGame(window_, game_, width, height);
    ShowWindow(window_, SW_SHOW);
    SetForegroundWindow(window_);
    SetActiveWindow(window_);
    SetWindowPos(window_, HWND_TOPMOST, 0, 0, 0, 0,
        SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
    if (session_) InterlockedExchange(&session_->menuVisible, 1);
    XBase::Log::Info("VI: 菜单已显示");
}

void Menu::HideMenu() {
    if (!window_ || !IsWindow(window_) || !IsWindowVisible(window_)) return;
    ShowWindow(window_, SW_HIDE);
    if (session_) InterlockedExchange(&session_->menuVisible, 0);
    SaveConfig();
    XBase::Log::Info("VI: 菜单已隐藏");
}

bool Menu::Draw() {
    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
    constexpr ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration |
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoBringToFrontOnFocus;
    ImGui::Begin("##XMenuVI", nullptr, flags);
    DrawHeader();
    DrawSidebar();
    ImGui::SameLine();
    ImGui::BeginChild("##content", ImVec2(0, 0), ImGuiChildFlags_None);
    ImGui::PushID(page_);
    switch (page_) {
    case 1: DrawPlayerPage(); break;
    case 2: DrawVehiclePage(); break;
    case 3: DrawNativePage(); break;
    case 4: DrawSettingsPage(); break;
    case 5: DrawLogPage(); break;
    case 6: DrawAboutPage(); break;
    default: DrawSessionPage(); break;
    }
    ImGui::PopID();
    ImGui::EndChild();
    DrawStatus();
    ImGui::End();
    ImGui::Render();

    const float background[4] = {0.043f, 0.047f, 0.058f, 1.0f};
    deviceContext_->OMSetRenderTargets(1, renderTarget_.GetAddressOf(), nullptr);
    deviceContext_->ClearRenderTargetView(renderTarget_.Get(), background);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    const HRESULT result = swapChain_->Present(1, 0);
    if (result == DXGI_ERROR_DEVICE_REMOVED || result == DXGI_ERROR_DEVICE_RESET) {
        return false;
    }
    return true;
}

void Menu::DrawHeader() {
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.86f, 0.76f, 1.0f, 1.0f));
    ImGui::TextUnformatted(T(Text::AppTitle, language_));
    ImGui::PopStyleColor();
    ImGui::SameLine();
    ImGui::TextDisabled("  %s  ·  %s", T(Text::AppSubtitle, language_),
        T(Text::AppVersion, language_));
    ImGui::SameLine();
    const char* hint = T(Text::CommonHint, language_);
    const float hintWidth = ImGui::CalcTextSize(hint).x;
    const float available = ImGui::GetContentRegionAvail().x;
    if (available > hintWidth) {
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + available - hintWidth);
    }
    ImGui::TextDisabled("%s", hint);
    ImGui::Separator();
}

void Menu::DrawSidebar() {
    constexpr Text entries[] = {
        Text::NavSession, Text::NavPlayer, Text::NavVehicle, Text::NavNative,
        Text::NavSettings, Text::NavLog, Text::NavAbout,
    };
    constexpr int count = sizeof(entries) / sizeof(entries[0]);

    ImGui::BeginChild("##sidebar", ImVec2(172, 0), ImGuiChildFlags_None,
        ImGuiWindowFlags_NoScrollbar);
    ImGui::Dummy(ImVec2(0, 4));
    for (int index = 0; index < count; ++index) {
        if (index == page_) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.36f, 0.26f, 0.50f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.96f, 1.0f, 1.0f));
        }
        if (ImGui::Button(T(entries[index], language_), ImVec2(-1, 40))) {
            page_ = index;
            const char* pages[] = {
                "session", "player", "vehicle", "native", "settings", "log", "about",
            };
            config_.lastPage = pages[index];
        }
        if (index == page_) ImGui::PopStyleColor(2);
        ImGui::Spacing();
    }
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    const XBase::VI::RuntimeInfo info = XBase::VI::GetRuntimeInfo();
    ImGui::TextDisabled("%s", T(Text::SessionNative, language_));
    ImGui::TextColored(info.ready ? ImVec4(0.42f, 0.88f, 0.60f, 1.0f)
                                  : ImVec4(0.95f, 0.62f, 0.42f, 1.0f),
        "%s", StateName(info.state, language_));
    ImGui::TextDisabled("%s: %zu", T(Text::SessionHandlers, language_), info.handlerCount);
    ImGui::EndChild();
}

void Menu::DrawSessionPage() {
    const XBase::VI::RuntimeInfo info = XBase::VI::GetRuntimeInfo();
    ImGui::TextUnformatted(T(Text::SessionTitle, language_));
    ImGui::Separator();
    ImGui::Spacing();

    if (ImGui::BeginTable("session", 2, ImGuiTableFlags_SizingStretchProp |
            ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH)) {
        const auto row = [&](Text label, const std::string& value) {
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TextDisabled("%s", T(label, language_));
            ImGui::TableSetColumnIndex(1);
            ImGui::TextWrapped("%s", value.c_str());
        };
        row(Text::SessionPid, std::to_string(GetCurrentProcessId()));
        row(Text::SessionProfile, info.profile ? info.profile : "unknown");
        row(Text::SessionImageBase, FormatAddress(info.imageBase));
        row(Text::SessionTimestamp, FormatHash(info.imageTimestamp));
        char size[32]{};
        std::snprintf(size, sizeof(size), "0x%08X", info.imageSize);
        row(Text::SessionImageSize, size);
        row(Text::SessionHandlers, std::to_string(info.handlerCount));
        row(Text::SessionNative, StateName(info.state, language_));
        row(Text::SessionHook, info.hookInstalled
            ? T(Text::CommonEnabled, language_) : T(Text::CommonDisabled, language_));
        row(Text::SessionLogFile, XBase::Log::GetLogFilePath());
        row(Text::SessionConfigFile, ConfigPath());
        ImGui::EndTable();
    }
    ImGui::Spacing();
    std::string probeMessage;
    {
        std::lock_guard lock(probeMutex_);
        probeMessage = probeMessage_;
    }
    if (!probeMessage.empty()) {
        ImGui::TextWrapped("%s", probeMessage.c_str());
    } else if (info.status && info.status[0]) {
        ImGui::TextWrapped("%s", info.status);
    }
    ImGui::Spacing();
    ImGui::BeginDisabled(probeRunning_.load(std::memory_order_acquire));
    if (ImGui::Button(T(Text::SessionReinit, language_), ImVec2(190, 0))) {
        StartNativeProbe(true);
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button(T(Text::CommonRefresh, language_), ImVec2(120, 0))) {
        XBase::VI::Refresh();
    }
    ImGui::Spacing();
    if (ImGui::Button(T(Text::CommonCopy, language_) , ImVec2(120, 0))) {
        XBase::Platform::SetClipboardText(XBase::Log::GetLogFilePath().c_str());
        SetStatus(Text::CommonCopied);
    }
    ImGui::SameLine();
    ImGui::TextDisabled("%s", T(Text::SessionNote, language_));
}

void Menu::DrawPlayerPage() {
    const XBase::VI::PlayerSnapshot player = XBase::VI::GetPlayerSnapshot();
    const XBase::VI::RuntimeInfo info = XBase::VI::GetRuntimeInfo();
    const bool available = info.ready;

    ImGui::TextUnformatted(T(Text::PlayerTitle, language_));
    ImGui::Separator();
    ImGui::Spacing();
    ImGui::TextDisabled("%s", T(Text::PlayerPed, language_));
    ImGui::SameLine();
    ImGui::Text("%s", FormatEntity(player.ped).c_str());
    ImGui::SameLine();
    if (player.valid) {
        ImGui::TextColored(ImVec4(0.42f, 0.88f, 0.60f, 1.0f), "%s",
            T(Text::PlayerReady, language_));
    } else {
        ImGui::TextColored(ImVec4(0.95f, 0.62f, 0.42f, 1.0f), "%s",
            T(Text::PlayerNotReady, language_));
    }
    ImGui::TextDisabled("%s: %s", T(Text::PlayerPosition, language_),
        FormatVector(player.position).c_str());

    ImGui::Spacing();
    ImGui::SeparatorText(T(Text::PlayerGod, language_));
    bool god = XBase::VI::PlayerInvincible();
    ImGui::BeginDisabled(!available);
    if (ImGui::Checkbox(T(Text::PlayerGod, language_), &god)) {
        if (XBase::VI::SetPlayerInvincible(god)) {
            config_.playerGod = god;
            SetStatus(god ? Text::CommonEnabled : Text::CommonDisabled);
        } else {
            SetStatus(XBase::VI::LastError(), true);
        }
    }
    ImGui::EndDisabled();
    ImGui::TextWrapped("%s", T(Text::PlayerGodHint, language_));

    ImGui::Spacing();
    ImGui::BeginDisabled(!available || !player.valid);
    if (ImGui::Button(T(Text::PlayerStamina, language_), ImVec2(190, 0))) {
        if (XBase::VI::RefillPlayerStamina()) SetStatus(Text::PlayerActionQueued);
        else SetStatus(XBase::VI::LastError(), true);
    }
    ImGui::EndDisabled();

    ImGui::Spacing();
    ImGui::SeparatorText(T(Text::PlayerWanted, language_));
    ImGui::SetNextItemWidth(240);
    ImGui::SliderInt(T(Text::PlayerWanted, language_), &config_.wantedLevel, 0, 10);
    ImGui::BeginDisabled(!available || !player.valid);
    if (ImGui::Button(T(Text::PlayerSetWanted, language_), ImVec2(190, 0))) {
        if (XBase::VI::SetWantedLevel(config_.wantedLevel)) {
            SetStatus(Text::PlayerActionQueued);
        } else {
            SetStatus(XBase::VI::LastError(), true);
        }
    }
    ImGui::SameLine();
    if (ImGui::Button(T(Text::PlayerClearWanted, language_), ImVec2(150, 0))) {
        if (XBase::VI::ClearWantedLevel()) {
            config_.wantedLevel = 0;
            SetStatus(Text::PlayerActionQueued);
        } else {
            SetStatus(XBase::VI::LastError(), true);
        }
    }
    ImGui::EndDisabled();

    ImGui::Spacing();
    ImGui::SeparatorText(T(Text::PlayerTeleportWaypoint, language_));
    ImGui::Checkbox(T(Text::PlayerTeleportVehicle, language_), &config_.teleportVehicle);
    ImGui::BeginDisabled(!available || !player.valid);
    if (ImGui::Button(T(Text::PlayerTeleportWaypoint, language_), ImVec2(230, 0))) {
        if (XBase::VI::TeleportToWaypoint(config_.teleportVehicle)) {
            SetStatus(Text::PlayerActionQueued);
        } else {
            SetStatus(XBase::VI::LastError(), true);
        }
    }
    ImGui::EndDisabled();
    ImGui::Spacing();
    ImGui::TextDisabled("%s", T(Text::PlayerHealthNote, language_));
}

void Menu::DrawVehiclePage() {
    const XBase::VI::VehicleSnapshot vehicle = XBase::VI::GetVehicleSnapshot();
    const XBase::VI::RuntimeInfo info = XBase::VI::GetRuntimeInfo();
    const bool available = info.ready;

    ImGui::TextUnformatted(T(Text::VehicleTitle, language_));
    ImGui::Separator();
    ImGui::Spacing();
    ImGui::TextDisabled("%s", T(Text::VehicleCurrent, language_));
    ImGui::SameLine();
    ImGui::Text("%s", FormatEntity(vehicle.vehicle).c_str());
    ImGui::SameLine();
    ImGui::TextColored(vehicle.valid ? ImVec4(0.42f, 0.88f, 0.60f, 1.0f)
                                     : ImVec4(0.95f, 0.62f, 0.42f, 1.0f),
        "%s", vehicle.valid ? T(Text::CommonReady, language_) : T(Text::VehicleNone, language_));
    ImGui::TextDisabled("%s: %s", T(Text::VehiclePosition, language_),
        FormatVector(vehicle.position).c_str());

    ImGui::Spacing();
    ImGui::SeparatorText(T(Text::VehicleGod, language_));
    bool god = XBase::VI::VehicleInvincible();
    ImGui::BeginDisabled(!available);
    if (ImGui::Checkbox(T(Text::VehicleGod, language_), &god)) {
        if (XBase::VI::SetVehicleInvincible(god)) {
            config_.vehicleGod = god;
            SetStatus(god ? Text::CommonEnabled : Text::CommonDisabled);
        } else {
            SetStatus(XBase::VI::LastError(), true);
        }
    }
    ImGui::EndDisabled();
    ImGui::TextWrapped("%s", T(Text::VehicleGodHint, language_));

    ImGui::Spacing();
    ImGui::BeginDisabled(!available || !vehicle.valid);
    if (ImGui::Button(T(Text::VehicleTeleportWaypoint, language_), ImVec2(250, 0))) {
        if (XBase::VI::TeleportVehicleToWaypoint()) {
            SetStatus(Text::PlayerActionQueued);
        } else {
            SetStatus(XBase::VI::LastError(), true);
        }
    }
    ImGui::EndDisabled();
    ImGui::Spacing();
    ImGui::TextWrapped("%s", T(Text::VehicleNote, language_));
}

void Menu::DrawNativePage() {
    const XBase::VI::RuntimeInfo info = XBase::VI::GetRuntimeInfo();
    ImGui::TextUnformatted(T(Text::NativeTitle, language_));
    ImGui::Separator();
    ImGui::Spacing();
    ImGui::Text("%s: %zu", T(Text::NativeCount, language_), info.handlerCount);
    ImGui::Spacing();

    ImGui::SetNextItemWidth(340);
    ImGui::InputText(T(Text::NativeHash, language_), nativeHash_, sizeof(nativeHash_));
    if (ImGui::Button(T(Text::NativeLookup, language_), ImVec2(170, 0))) {
        errno = 0;
        char* end = nullptr;
        const unsigned long long value = std::strtoull(nativeHash_, &end, 0);
        if (errno != 0 || end == nativeHash_ || !end || *end != '\0') {
            nativeHashQueried_ = false;
            SetStatus(Text::NativeInvalid, true);
        } else {
            nativeHashQueried_ = true;
            nativeHashFound_ = XBase::VI::HasHandler(value);
            SetStatus(nativeHashFound_ ? Text::NativeFound : Text::NativeMissing,
                !nativeHashFound_);
        }
    }
    if (nativeHashQueried_) {
        ImGui::SameLine();
        ImGui::TextColored(nativeHashFound_ ? ImVec4(0.42f, 0.88f, 0.60f, 1.0f)
                                            : ImVec4(0.95f, 0.62f, 0.42f, 1.0f),
            "%s", nativeHashFound_ ? T(Text::NativeFound, language_)
                                   : T(Text::NativeMissing, language_));
    }

    ImGui::Spacing();
    ImGui::SeparatorText(T(Text::NativeKnown, language_));
    if (ImGui::BeginTable("natives", 3, ImGuiTableFlags_RowBg |
            ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_SizingStretchProp)) {
        ImGui::TableSetupColumn("name", ImGuiTableColumnFlags_WidthStretch, 0.42f);
        ImGui::TableSetupColumn("hash", ImGuiTableColumnFlags_WidthStretch, 0.43f);
        ImGui::TableSetupColumn("state", ImGuiTableColumnFlags_WidthStretch, 0.15f);
        ImGui::TableHeadersRow();
        for (const KnownNative& item : kKnownNatives) {
            const bool found = XBase::VI::HasHandler(item.hash);
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TextUnformatted(item.name);
            ImGui::TableSetColumnIndex(1);
            ImGui::TextUnformatted(FormatHash(item.hash).c_str());
            ImGui::TableSetColumnIndex(2);
            ImGui::TextColored(found ? ImVec4(0.42f, 0.88f, 0.60f, 1.0f)
                                     : ImVec4(0.95f, 0.62f, 0.42f, 1.0f),
                "%s", found ? T(Text::NativeBound, language_)
                            : T(Text::CommonUnavailable, language_));
        }
        ImGui::EndTable();
    }
    ImGui::Spacing();
    ImGui::TextWrapped("%s", T(Text::NativeNote, language_));
}

void Menu::DrawSettingsPage() {
    ImGui::TextUnformatted(T(Text::SettingsTitle, language_));
    ImGui::Separator();
    ImGui::Spacing();

    const char* languages[] = {"简体中文", "English"};
    int languageIndex = language_ == Language::English ? 1 : 0;
    ImGui::SetNextItemWidth(220);
    if (ImGui::Combo(T(Text::SettingsLanguage, language_), &languageIndex,
            languages, 2)) {
        language_ = languageIndex == 1 ? Language::English : Language::Chinese;
        config_.language = LanguageCode(language_);
        SetLanguage(config_.language);
    }

    const char* themes[] = {
        T(Text::SettingsThemeDark, language_),
        T(Text::SettingsThemeMidnight, language_),
    };
    ImGui::SetNextItemWidth(220);
    if (ImGui::Combo(T(Text::SettingsTheme, language_), &config_.theme, themes, 2)) {
        ApplyTheme(config_.theme);
    }

    const char* hotkeyLabels[] = {
        "M", "Insert", "Home", "Delete",
        "F1", "F2", "F3", "F4", "F5", "F6",
        "F7", "F8", "F9", "F10", "F11", "F12",
    };
    ImGui::SetNextItemWidth(220);
    if (ImGui::Combo(T(Text::SettingsHotkey, language_), &hotkeyIndex_,
            hotkeyLabels, static_cast<int>(kHotkeyCount))) {
        config_.hotkey = kHotkeys[hotkeyIndex_];
    }

    ImGui::SetNextItemWidth(260);
    ImGui::SliderInt(T(Text::SettingsWidth, language_), &config_.width, 640, 1600);
    ImGui::SetNextItemWidth(260);
    ImGui::SliderInt(T(Text::SettingsHeight, language_), &config_.height, 480, 1200);

    ImGui::Checkbox(T(Text::SettingsUnknown, language_), &config_.allowUnknownProfile);
    if (ImGui::Checkbox(T(Text::SettingsStackTrace, language_), &config_.stackTrace)) {
        XBase::Log::SetStackTraceEnabled(config_.stackTrace);
    }
    ImGui::TextWrapped("%s", T(Text::SettingsRestartHint, language_));

    ImGui::Spacing();
    if (ImGui::Button(T(Text::SettingsSave, language_), ImVec2(180, 0))) {
        SaveConfig();
        SetStatus(Text::StatusConfigSaved);
    }
    ImGui::SameLine();
    ImGui::BeginDisabled(probeRunning_.load(std::memory_order_acquire));
    if (ImGui::Button(T(Text::SettingsReloadNative, language_), ImVec2(180, 0))) {
        StartNativeProbe(true);
    }
    ImGui::EndDisabled();

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::TextDisabled("%s: %s", T(Text::SessionConfigFile, language_),
        ConfigPath().c_str());
    ImGui::TextDisabled("%s: %s", T(Text::SessionLogFile, language_),
        LogPath().c_str());
}

void Menu::DrawLogPage() {
    ImGui::TextUnformatted(T(Text::LogTitle, language_));
    ImGui::Separator();
    ImGui::Spacing();
    if (ImGui::Button(T(Text::CommonRefresh, language_), ImVec2(120, 0))) {
        XBase::Log::GetEntries();
    }
    ImGui::SameLine();
    if (ImGui::Button(T(Text::LogClearView, language_), ImVec2(120, 0))) {
        SetStatus(Text::LogEmpty);
    }
    ImGui::SameLine();
    ImGui::TextDisabled("%s", XBase::Log::GetLogFilePath().c_str());
    ImGui::Spacing();
    ImGui::BeginChild("##log", ImVec2(0, 0), ImGuiChildFlags_Borders);
    const auto entries = XBase::Log::GetEntries();
    if (entries.empty()) {
        ImGui::TextDisabled("%s", T(Text::LogEmpty, language_));
    } else {
        const std::size_t start = entries.size() > 500 ? entries.size() - 500 : 0;
        for (std::size_t index = start; index < entries.size(); ++index) {
            const auto& entry = entries[index];
            ImVec4 color(0.84f, 0.86f, 0.90f, 1.0f);
            if (entry.level == XBase::Log::Level::Warn) {
                color = ImVec4(0.96f, 0.78f, 0.40f, 1.0f);
            } else if (entry.level == XBase::Log::Level::Error) {
                color = ImVec4(1.0f, 0.46f, 0.46f, 1.0f);
            } else if (entry.level == XBase::Log::Level::Debug) {
                color = ImVec4(0.60f, 0.63f, 0.70f, 1.0f);
            }
            ImGui::TextColored(color, "[%s] %s", entry.timestamp.c_str(),
                entry.text.c_str());
        }
        if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY() - 4.0f) {
            ImGui::SetScrollHereY(1.0f);
        }
    }
    ImGui::EndChild();
    ImGui::TextWrapped("%s", T(Text::LogNote, language_));
}

void Menu::DrawAboutPage() {
    ImGui::TextUnformatted(T(Text::AboutTitle, language_));
    ImGui::Separator();
    ImGui::Spacing();
    ImGui::Text("%s %s", T(Text::AppTitle, language_), T(Text::AppVersion, language_));
    ImGui::TextDisabled("%s", T(Text::AppAuthor, language_));
    ImGui::Spacing();
    ImGui::TextWrapped("%s", T(Text::AppDescription, language_));
    ImGui::Spacing();
    if (ImGui::Button(T(Text::AboutGithub, language_), ImVec2(130, 0))) {
        XBase::Platform::OpenExternal("https://github.com/YuiNijika/XMenu");
    }
    ImGui::SameLine();
    if (ImGui::Button(T(Text::AboutSite, language_), ImVec2(130, 0))) {
        XBase::Platform::OpenExternal("https://blog.miomoe.cn/docs");
    }
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::TextWrapped("%s", T(Text::AboutCredits, language_));
    ImGui::Spacing();
    ImGui::TextColored(ImVec4(0.96f, 0.78f, 0.40f, 1.0f), "%s",
        T(Text::AboutWarning, language_));
    ImGui::Spacing();
    ImGui::TextWrapped("%s", T(Text::AboutDisclaimer, language_));
}

void Menu::DrawStatus() {
    if (status_.empty()) return;
    if (XBase::Platform::MonotonicMilliseconds() > statusUntil_) {
        status_.clear();
        return;
    }
    const ImVec4 color = statusError_ ? ImVec4(1.0f, 0.46f, 0.46f, 1.0f)
                                      : ImVec4(0.60f, 0.88f, 0.68f, 1.0f);
    ImGui::SetCursorPosY(ImGui::GetWindowHeight() - 28.0f);
    ImGui::TextColored(color, "%s", status_.c_str());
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
        probeMessage_ = T(Text::StatusNativeInit, language_);
    }
    probeSucceeded_ = false;
    if (session_) InterlockedExchange(&session_->nativeReady, 0);

    const Language language = language_;
    const bool allowUnknownProfile = config_.allowUnknownProfile;
    const bool playerGod = config_.playerGod;
    const bool vehicleGod = config_.vehicleGod;
    probeThread_ = std::thread([this, reinitialize, language, allowUnknownProfile,
        playerGod, vehicleGod] {
        if (reinitialize && XBase::VI::IsReady()) {
            const bool stopped = XBase::VI::Shutdown();
            if (!stopped) {
                {
                    std::lock_guard lock(probeMutex_);
                    probeMessage_ = T(Text::StatusUnloadBlocked, language);
                }
                probeRunning_.store(false, std::memory_order_release);
                return;
            }
        }
        const bool ok = XBase::VI::Initialize(allowUnknownProfile);
        if (ok && playerGod && !XBase::VI::SetPlayerInvincible(true)) {
            XBase::Log::Warn(std::string("VI: 无法恢复玩家无敌设置：") +
                XBase::VI::LastError());
        }
        if (ok && vehicleGod && !XBase::VI::SetVehicleInvincible(true)) {
            XBase::Log::Warn(std::string("VI: 无法恢复载具无敌设置：") +
                XBase::VI::LastError());
        }
        const XBase::VI::RuntimeInfo info = XBase::VI::GetRuntimeInfo();
        std::string message = ok ? T(Text::StatusNativeRunning, language)
                                 : XBase::VI::LastError();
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
            const int size = MultiByteToWideChar(CP_UTF8, 0, profile.c_str(), -1,
                session_->profile, 64);
            if (size > 0) session_->profile[63] = L'\0';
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
            config_.width = static_cast<int>(std::lround(
                static_cast<float>(bounds.right - bounds.left) / dpiScale_));
            config_.height = static_cast<int>(std::lround(
                static_cast<float>(bounds.bottom - bounds.top) / dpiScale_));
            config_.width = std::clamp(config_.width, 640, 1920);
            config_.height = std::clamp(config_.height, 480, 1440);
        }
    }
    config_.language = LanguageCode(language_);
    if (!Save(config_)) {
        SetStatus(language_ == Language::English
            ? "Failed to save the configuration"
            : "配置保存失败", true);
    }
}

void Menu::SetStatus(Text message, bool error) {
    SetStatus(T(message, language_), error);
}

void Menu::SetStatus(const std::string& message, bool error) {
    status_ = message;
    statusError_ = error;
    statusUntil_ = XBase::Platform::MonotonicMilliseconds() + 5000;
}

} // namespace xmv
