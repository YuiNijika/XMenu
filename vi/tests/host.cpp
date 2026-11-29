#include <Windows.h>

#include <string>

namespace {

LRESULT CALLBACK HostWindowProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    if (message == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    constexpr wchar_t kClassName[] = L"XMenuVI.TestHost";
    WNDCLASSW windowClass{};
    windowClass.lpfnWndProc = &HostWindowProc;
    windowClass.hInstance = instance;
    windowClass.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    windowClass.lpszClassName = kClassName;
    if (!RegisterClassW(&windowClass)) return 1;

    HWND window = CreateWindowExW(WS_EX_TOOLWINDOW, kClassName,
        L"XMenu VI Test Host", WS_OVERLAPPEDWINDOW,
        -30000, -30000, 480, 320, nullptr, nullptr, instance, nullptr);
    if (!window) return 1;
    ShowWindow(window, SW_SHOW);
    SetWindowPos(window, nullptr, -30000, -30000, 480, 320,
        SWP_NOZORDER | SWP_SHOWWINDOW);
    UpdateWindow(window);

    const ULONGLONG deadline = GetTickCount64() + 30000;
    while (GetTickCount64() < deadline) {
        MsgWaitForMultipleObjects(0, nullptr, FALSE, 20, QS_ALLINPUT);
        MSG message{};
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
            if (message.message == WM_QUIT) {
                DestroyWindow(window);
                UnregisterClassW(kClassName, instance);
                return 0;
            }
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }
    DestroyWindow(window);
    UnregisterClassW(kClassName, instance);
    return 0;
}
