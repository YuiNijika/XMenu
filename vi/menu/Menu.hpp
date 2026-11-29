#pragma once

#include "core/Config.hpp"

#include <Windows.h>

#include <atomic>
#include <mutex>
#include <string>
#include <thread>

namespace xmv {

namespace ipc {
struct Session;
}

// VI 菜单宿主：负责顶层窗口、热键和 WebView2 承载，具体功能由 XBase::VI
// 与 XBase::VIWebBridge 提供，界面由 React 页面渲染。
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

    void RegisterBridgeMethods();
    void ShowMenu(HWND game);
    void HideMenu();
    void StartNativeProbe(bool reinitialize);
    void SaveConfig();
    [[nodiscard]] UINT HotkeyVirtualKey() const;

    HINSTANCE instance_ = nullptr;
    HWND window_ = nullptr;
    HWND game_ = nullptr;
    ipc::Session* session_ = nullptr;
    bool classRegistered_ = false;
    bool visible_ = false;
    float dpiScale_ = 1.0f;

    Config config_;

    std::atomic<bool> unloadRequested_{false};
    std::atomic<bool> probeRunning_{false};
    std::thread probeThread_;
    std::mutex probeMutex_;
    std::string probeMessage_;
    bool probeSucceeded_ = false;
};

} // namespace xmv
