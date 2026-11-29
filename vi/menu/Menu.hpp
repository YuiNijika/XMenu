#pragma once

#include "core/Config.hpp"
#include "data/Text.hpp"

#include <Windows.h>
#include <d3d11.h>
#include <wrl/client.h>

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>

struct ImGuiContext;

namespace xmv {

namespace ipc {
struct Session;
}

class Menu {
public:
    Menu(HINSTANCE instance, Config config);
    ~Menu();

    bool Initialize(HWND game);
    void Run(HWND game);
    void SetSession(ipc::Session* session);
    void RequestUnload();
    [[nodiscard]] bool UnloadRequested() const;
    [[nodiscard]] HWND Window() const { return window_; }

private:
    static LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
    LRESULT HandleMessage(HWND window, UINT message, WPARAM wparam, LPARAM lparam);

    bool CreateDevice(D3D_DRIVER_TYPE driver, const DXGI_SWAP_CHAIN_DESC& description);
    bool InitializeImGui();
    void ApplyTheme(int theme);
    void ShowMenu(HWND game);
    void HideMenu();
    bool Draw();
    void DrawSidebar();
    void DrawSessionPage();
    void DrawPlayerPage();
    void DrawVehiclePage();
    void DrawNativePage();
    void DrawSettingsPage();
    void DrawLogPage();
    void DrawAboutPage();
    void DrawHeader();
    void DrawStatus();

    void StartNativeProbe(bool reinitialize);
    void SaveConfig();
    void SetStatus(Text message, bool error = false);
    void SetStatus(const std::string& message, bool error = false);
    [[nodiscard]] UINT HotkeyVirtualKey() const;

    HINSTANCE instance_ = nullptr;
    HWND window_ = nullptr;
    HWND game_ = nullptr;
    ipc::Session* session_ = nullptr;
    bool classRegistered_ = false;
    bool win32Ready_ = false;
    bool dx11Ready_ = false;
    bool fontAvailable_ = false;
    float dpiScale_ = 1.0f;
    int page_ = 0;
    int hotkeyIndex_ = 0;

    Config config_;
    Language language_ = Language::Chinese;

    std::string status_;
    bool statusError_ = false;
    std::uint64_t statusUntil_ = 0;

    char nativeHash_[64] = "0x2DFE46C8D8A0DAA1";
    bool nativeHashQueried_ = false;
    bool nativeHashFound_ = false;

    std::atomic<bool> unloadRequested_{false};
    std::atomic<bool> probeRunning_{false};
    std::thread probeThread_;
    std::mutex probeMutex_;
    std::string probeMessage_;
    bool probeSucceeded_ = false;

    ImGuiContext* context_ = nullptr;
    Microsoft::WRL::ComPtr<IDXGISwapChain> swapChain_;
    Microsoft::WRL::ComPtr<ID3D11Device> device_;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> deviceContext_;
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> renderTarget_;
};

} // namespace xmv
