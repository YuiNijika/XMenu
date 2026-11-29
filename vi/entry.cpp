#include "core/Config.hpp"
#include "core/Ipc.hpp"
#include "menu/Menu.hpp"

#include <XBase/Log.h>
#include <XBase/Platform.h>
#include <XBase/VI.h>

#include <Windows.h>

#include <algorithm>
#include <string>

namespace {

struct WindowSearch {
    DWORD processId = 0;
    HWND best = nullptr;
    long bestArea = 0;
};

BOOL CALLBACK FindGameWindowCallback(HWND window, LPARAM parameter) {
    auto* search = reinterpret_cast<WindowSearch*>(parameter);
    DWORD owner = 0;
    GetWindowThreadProcessId(window, &owner);
    if (owner != search->processId) return TRUE;
    if (!IsWindowVisible(window) || IsIconic(window)) return TRUE;

    wchar_t className[128]{};
    GetClassNameW(window, className, 128);
    if (wcscmp(className, L"XMenuVI.MenuWindow") == 0) return TRUE;

    RECT bounds{};
    if (!GetWindowRect(window, &bounds)) return TRUE;
    const long area = (bounds.right - bounds.left) * (bounds.bottom - bounds.top);
    if (area > search->bestArea) {
        search->bestArea = area;
        search->best = window;
    }
    return TRUE;
}

HWND FindGameWindow(DWORD pid) {
    WindowSearch search{pid};
    EnumWindows(&FindGameWindowCallback, reinterpret_cast<LPARAM>(&search));
    return search.best;
}

void ReportStartup(xmv::ipc::Session* session, xmv::ipc::Startup startup,
    const char* message = nullptr) {
    if (!session) return;
    if (message) {
        const std::wstring wide = XBase::Platform::Utf8ToWide(message);
        wcsncpy_s(session->message, wide.c_str(), _TRUNCATE);
    }
    InterlockedExchange(&session->startup, static_cast<LONG>(startup));
}

DWORD RunSession(HINSTANCE instance) {
    XBase::Log::InitForMod("XMenu");
    const xmv::Config config = xmv::Load();
    XBase::Log::SetStackTraceEnabled(config.stackTrace);
    XBase::Log::Info("VI: XMenu 菜单会话启动，PID " +
        std::to_string(GetCurrentProcessId()));

    const DWORD pid = GetCurrentProcessId();
    xmv::ipc::Handle mapping(OpenFileMappingW(FILE_MAP_WRITE, FALSE,
        xmv::ipc::Name(pid, L".state").c_str()));
    xmv::ipc::SessionView session(mapping.value, FILE_MAP_WRITE);
    xmv::ipc::Session* state = session.data;

    HWND game = nullptr;
    if (state) game = reinterpret_cast<HWND>(state->gameWindow);
    if (!game || !IsWindow(game)) game = FindGameWindow(pid);
    if (!game) {
        const char* message = "未找到游戏窗口；请从加载器启动游戏后再注入";
        ReportStartup(state, xmv::ipc::Startup::InvalidWindow, message);
        XBase::Log::Error(std::string("VI: ") + message);
        XBase::Log::Shutdown();
        return 1;
    }

    DWORD owner = 0;
    GetWindowThreadProcessId(game, &owner);
    if (owner != pid) {
        const char* message = "目标窗口不属于当前游戏进程";
        ReportStartup(state, xmv::ipc::Startup::InvalidWindow, message);
        XBase::Log::Error(std::string("VI: ") + message);
        XBase::Log::Shutdown();
        return 1;
    }

    bool shutdownSafe = true;
    {
        xmv::Menu menu(instance, config);
        menu.SetSession(state);
        if (!menu.Initialize(game)) {
            const char* message = "菜单窗口或 WebView2 后端初始化失败";
            ReportStartup(state, xmv::ipc::Startup::GraphicsError, message);
            XBase::Log::Error(std::string("VI: ") + message);
            XBase::Log::Shutdown();
            return 1;
        }
        ReportStartup(state, xmv::ipc::Startup::Ready, "菜单已就绪");
        menu.Run(game);
    }

    shutdownSafe = XBase::VI::Shutdown();
    if (!shutdownSafe) {
        XBase::Log::Error("VI: Hook 无法安全移除，XMenuVI.dll 将保持加载");
    }
    XBase::Log::Info("VI: XMenu 菜单会话结束");
    XBase::Log::Shutdown();
    return shutdownSafe ? 0 : 2;
}

DWORD WINAPI SessionThread(void* parameter) {
    const auto module = static_cast<HINSTANCE>(parameter);
    const DWORD result = RunSession(module);
    if (result == 2) {
        HMODULE pinned{};
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                GET_MODULE_HANDLE_EX_FLAG_PIN,
            reinterpret_cast<LPCWSTR>(&SessionThread), &pinned);
    }
    FreeLibraryAndExitThread(module, result);
}

} // namespace

BOOL APIENTRY DllMain(HINSTANCE instance, DWORD reason, void*) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(instance);
        const HANDLE thread = CreateThread(nullptr, 0, &SessionThread, instance, 0, nullptr);
        if (!thread) return FALSE;
        CloseHandle(thread);
    }
    return TRUE;
}
