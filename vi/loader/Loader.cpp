#include "core/Ipc.hpp"

#include <Windows.h>

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <cstdio>
#include <cwchar>
#include <cwctype>
#include <string>
#include <vector>

namespace {

constexpr UINT kShowMenuMessage = WM_APP + 3;
constexpr UINT kUnloadMessage = WM_APP + 2;
constexpr wchar_t kMenuClass[] = L"XMenuVI.MenuWindow";

struct WindowEntry {
    HWND window = nullptr;
    DWORD pid = 0;
    std::wstring title;
    std::wstring executable;
    long area = 0;
    bool isVictory = false;
};

bool ContainsCaseInsensitive(const std::wstring& text, const wchar_t* needle) {
    if (text.empty() || !needle || !needle[0]) return false;
    const std::size_t needleLength = std::wcslen(needle);
    if (text.size() < needleLength) return false;
    for (std::size_t offset = 0; offset + needleLength <= text.size(); ++offset) {
        bool match = true;
        for (std::size_t index = 0; index < needleLength; ++index) {
            if (towlower(text[offset + index]) != towlower(needle[index])) {
                match = false;
                break;
            }
        }
        if (match) return true;
    }
    return false;
}

std::wstring ProcessPath(DWORD pid) {
    wchar_t buffer[32768]{};
    DWORD size = static_cast<DWORD>(sizeof(buffer) / sizeof(buffer[0]));
    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (process) {
        QueryFullProcessImageNameW(process, 0, buffer, &size);
        CloseHandle(process);
    }
    return buffer;
}

std::wstring Utf8ToWide(const char* text) {
    if (!text || !text[0]) return {};
    const int size = MultiByteToWideChar(CP_UTF8, 0, text, -1, nullptr, 0);
    if (size <= 1) return {};
    std::wstring result(static_cast<std::size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text, -1, result.data(), size);
    result.resize(static_cast<std::size_t>(size) - 1);
    return result;
}

BOOL CALLBACK EnumWindowsCallback(HWND window, LPARAM parameter) {
    auto* entries = reinterpret_cast<std::vector<WindowEntry>*>(parameter);
    if (!IsWindowVisible(window) || IsIconic(window)) return TRUE;

    wchar_t className[128]{};
    GetClassNameW(window, className, 128);
    if (wcscmp(className, kMenuClass) == 0) return TRUE;
    static const wchar_t* ignored[] = {
        L"Shell_TrayWnd", L"Progman", L"WorkerW", L"DV2ControlHost",
    };
    for (const wchar_t* name : ignored) {
        if (wcscmp(className, name) == 0) return TRUE;
    }

    wchar_t title[512]{};
    const int titleLength = GetWindowTextW(window, title, 512);
    if (titleLength <= 0) return TRUE;

    DWORD pid = 0;
    GetWindowThreadProcessId(window, &pid);
    if (!pid || pid == GetCurrentProcessId()) return TRUE;

    RECT bounds{};
    if (!GetWindowRect(window, &bounds)) return TRUE;
    const long area = (bounds.right - bounds.left) * (bounds.bottom - bounds.top);
    if (area <= 0) return TRUE;

    const std::wstring executable = ProcessPath(pid);
    const bool isVictory = ContainsCaseInsensitive(executable, L"victory");
    entries->push_back({window, pid, title, executable, area, isVictory});
    return TRUE;
}

std::vector<WindowEntry> ListWindows() {
    std::vector<WindowEntry> entries;
    EnumWindows(&EnumWindowsCallback, reinterpret_cast<LPARAM>(&entries));
    std::sort(entries.begin(), entries.end(), [](const WindowEntry& left,
        const WindowEntry& right) {
        if (left.isVictory != right.isVictory) return left.isVictory;
        if (left.pid != right.pid) return left.pid < right.pid;
        return left.area > right.area;
    });
    std::vector<WindowEntry> unique;
    for (const WindowEntry& entry : entries) {
        const bool seen = std::any_of(unique.begin(), unique.end(),
            [&](const WindowEntry& item) { return item.pid == entry.pid; });
        if (!seen) unique.push_back(entry);
    }
    return unique;
}

HWND FindLargestWindow(DWORD pid) {
    struct Search {
        DWORD pid;
        HWND window;
        long area;
    } search{pid, nullptr, 0};
    EnumWindows([](HWND window, LPARAM parameter) -> BOOL {
        auto* search = reinterpret_cast<Search*>(parameter);
        DWORD owner = 0;
        GetWindowThreadProcessId(window, &owner);
        if (owner != search->pid || !IsWindowVisible(window)) return TRUE;
        wchar_t className[128]{};
        GetClassNameW(window, className, 128);
        if (wcscmp(className, kMenuClass) == 0) return TRUE;
        RECT bounds{};
        if (!GetWindowRect(window, &bounds)) return TRUE;
        const long area = (bounds.right - bounds.left) * (bounds.bottom - bounds.top);
        if (area > search->area) {
            search->area = area;
            search->window = window;
        }
        return TRUE;
    }, reinterpret_cast<LPARAM>(&search));
    return search.window;
}

HWND FindMenuWindow(DWORD pid) {
    struct Search {
        DWORD pid;
        HWND window;
    } search{pid, nullptr};
    EnumWindows([](HWND window, LPARAM parameter) -> BOOL {
        auto* search = reinterpret_cast<Search*>(parameter);
        DWORD owner = 0;
        GetWindowThreadProcessId(window, &owner);
        if (owner != search->pid) return TRUE;
        wchar_t className[128]{};
        GetClassNameW(window, className, 128);
        if (wcscmp(className, kMenuClass) == 0) {
            search->window = window;
            return FALSE;
        }
        return TRUE;
    }, reinterpret_cast<LPARAM>(&search));
    return search.window;
}

bool IsX64Executable(const std::wstring& path) {
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
        OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    IMAGE_DOS_HEADER dos{};
    DWORD read = 0;
    bool ok = ReadFile(file, &dos, sizeof(dos), &read, nullptr) && read == sizeof(dos) &&
        dos.e_magic == IMAGE_DOS_SIGNATURE;
    if (ok) {
        SetFilePointer(file, dos.e_lfanew, nullptr, FILE_BEGIN);
        IMAGE_NT_HEADERS64 nt{};
        ok = ReadFile(file, &nt, sizeof(nt), &read, nullptr) && read >= sizeof(DWORD) &&
            nt.Signature == IMAGE_NT_SIGNATURE &&
            nt.OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR64_MAGIC;
    }
    CloseHandle(file);
    return ok;
}

bool InjectDll(DWORD pid, const std::wstring& dllPath) {
    HANDLE process = OpenProcess(PROCESS_CREATE_THREAD | PROCESS_QUERY_LIMITED_INFORMATION |
            PROCESS_VM_OPERATION | PROCESS_VM_WRITE, FALSE, pid);
    if (!process) {
        std::printf("OpenProcess failed: %lu\n", GetLastError());
        return false;
    }

    const SIZE_T bytes = (dllPath.size() + 1) * sizeof(wchar_t);
    void* remote = VirtualAllocEx(process, nullptr, bytes, MEM_COMMIT | MEM_RESERVE,
        PAGE_READWRITE);
    if (!remote) {
        std::printf("VirtualAllocEx failed: %lu\n", GetLastError());
        CloseHandle(process);
        return false;
    }

    bool ok = WriteProcessMemory(process, remote, dllPath.c_str(), bytes, nullptr) != FALSE;
    if (!ok) std::printf("WriteProcessMemory failed: %lu\n", GetLastError());

    HMODULE kernel = GetModuleHandleW(L"kernel32.dll");
    const auto loadLibrary = reinterpret_cast<LPTHREAD_START_ROUTINE>(
        GetProcAddress(kernel, "LoadLibraryW"));
    HANDLE thread = ok ? CreateRemoteThread(process, nullptr, 0, loadLibrary, remote,
        0, nullptr) : nullptr;
    if (!thread) {
        std::printf("CreateRemoteThread failed: %lu\n", GetLastError());
        ok = false;
    } else {
        const DWORD wait = WaitForSingleObject(thread, 15000);
        DWORD module = 0;
        if (wait == WAIT_OBJECT_0) GetExitCodeThread(thread, &module);
        if (wait != WAIT_OBJECT_0 || module == 0) {
            std::printf("LoadLibraryW in target failed.\n");
            ok = false;
        } else {
            std::printf("DLL loaded at 0x%llX in target.\n",
                static_cast<unsigned long long>(module));
        }
        CloseHandle(thread);
    }

    VirtualFreeEx(process, remote, 0, MEM_RELEASE);
    CloseHandle(process);
    return ok;
}

std::wstring LoaderDirectory() {
    std::wstring buffer(MAX_PATH, L'\0');
    for (;;) {
        const DWORD length = GetModuleFileNameW(nullptr, buffer.data(),
            static_cast<DWORD>(buffer.size()));
        if (length == 0) return L".";
        if (length < buffer.size() - 1) {
            buffer.resize(length);
            break;
        }
        buffer.resize(buffer.size() * 2);
    }
    const std::size_t slash = buffer.find_last_of(L"\\/");
    return slash == std::wstring::npos ? L"." : buffer.substr(0, slash);
}

void PrintWindows(const std::vector<WindowEntry>& entries) {
    std::printf("Visible game windows (Victory launcher first):\n");
    for (std::size_t index = 0; index < entries.size(); ++index) {
        std::printf("  [%zu] PID %lu  %ls", index + 1, entries[index].pid,
            entries[index].title.c_str());
        if (entries[index].isVictory) std::printf("  [Victory]");
        std::printf("\n");
        if (!entries[index].executable.empty()) {
            std::printf("       %ls\n", entries[index].executable.c_str());
        }
    }
}

bool WaitForStartup(xmv::ipc::Session* session, DWORD timeoutMs) {
    const ULONGLONG deadline = GetTickCount64() + timeoutMs;
    while (GetTickCount64() < deadline) {
        const LONG startup = InterlockedCompareExchange(&session->startup,
            static_cast<LONG>(xmv::ipc::Startup::Starting),
            static_cast<LONG>(xmv::ipc::Startup::Starting));
        if (startup != static_cast<LONG>(xmv::ipc::Startup::Starting)) return true;
        Sleep(50);
    }
    return false;
}

int Attach(DWORD pid, const std::wstring& dllPath, bool showOnly) {
    const HWND existing = FindMenuWindow(pid);
    if (existing) {
        std::printf("XMenu VI is already loaded in PID %lu.\n", pid);
        if (showOnly) PostMessageW(existing, kShowMenuMessage, 0, 0);
        return 0;
    }
    if (showOnly) {
        std::printf("XMenu VI is not loaded in PID %lu.\n", pid);
        return 1;
    }

    const HWND game = FindLargestWindow(pid);
    if (!game) {
        std::printf("No visible window belongs to PID %lu.\n", pid);
        return 1;
    }
    if (!IsX64Executable(dllPath)) {
        std::printf("XMenuVI.dll is missing or is not an x64 PE: %ls\n", dllPath.c_str());
        return 1;
    }

    const std::wstring mappingName = xmv::ipc::Name(pid, L".state");
    xmv::ipc::Handle mapping(CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr,
        PAGE_READWRITE, 0, sizeof(xmv::ipc::Session), mappingName.c_str()));
    if (!mapping) {
        std::printf("CreateFileMapping failed: %lu\n", GetLastError());
        return 1;
    }
    xmv::ipc::SessionView session(mapping.value, FILE_MAP_WRITE);
    if (!session.data) {
        std::printf("MapViewOfFile failed: %lu\n", GetLastError());
        return 1;
    }
    session.data->gameWindow = reinterpret_cast<ULONG_PTR>(game);
    session.data->startup = static_cast<LONG>(xmv::ipc::Startup::Starting);

    std::printf("Injecting %ls into PID %lu...\n", dllPath.c_str(), pid);
    if (!InjectDll(pid, dllPath)) return 1;

    if (!WaitForStartup(session.data, 20000)) {
        std::printf("Injection returned, but the menu did not report readiness.\n");
        return 1;
    }
    const LONG startup = session.data->startup;
    if (startup == static_cast<LONG>(xmv::ipc::Startup::Ready)) {
        std::printf("XMenu VI is ready. Press M in the game.\n");
        return 0;
    }
    std::printf("Menu startup failed (%ld): %ls\n", startup, session.data->message);
    return 1;
}

int Eject(DWORD pid) {
    const HWND menu = FindMenuWindow(pid);
    if (!menu) {
        std::printf("XMenu VI is not loaded in PID %lu.\n", pid);
        return 1;
    }
    PostMessageW(menu, kUnloadMessage, 0, 0);
    for (int attempt = 0; attempt < 120; ++attempt) {
        Sleep(50);
        if (!FindMenuWindow(pid)) {
            std::printf("XMenu VI unloaded from PID %lu.\n", pid);
            return 0;
        }
    }
    std::printf("Unload was requested, but the menu window is still present. "
        "The hook may have pinned the DLL.\n");
    return 1;
}

void PrintUsage() {
    std::printf(
        "XMenuVILoader - GTA VI x64 menu injector\n"
        "  XMenuVILoader.exe                 interactive window picker\n"
        "  XMenuVILoader.exe --list         list visible game windows\n"
        "  XMenuVILoader.exe --pid <pid>    inject into a PID\n"
        "  XMenuVILoader.exe --show <pid>   show an already loaded menu\n"
        "  XMenuVILoader.exe --eject <pid>  unload the menu from a PID\n"
        "  --dll <path>                     use a specific XMenuVI.dll\n");
}

} // namespace

int main(int argc, char** argv) {
    SetConsoleOutputCP(CP_UTF8);
    std::wstring dllPath = LoaderDirectory() + L"\\XMenuVI.dll";
    DWORD pid = 0;
    enum class Mode { Interactive, List, Attach, Show, Eject } mode = Mode::Interactive;

    for (int index = 1; index < argc; ++index) {
        const std::string argument = argv[index];
        if (argument == "--help" || argument == "-h") {
            PrintUsage();
            return 0;
        }
        if (argument == "--list") {
            mode = Mode::List;
            continue;
        }
        if (argument == "--dll" && index + 1 < argc) {
            dllPath = Utf8ToWide(argv[++index]);
            continue;
        }
        if (argument == "--pid" && index + 1 < argc) {
            pid = static_cast<DWORD>(std::strtoul(argv[++index], nullptr, 10));
            mode = Mode::Attach;
            continue;
        }
        if (argument == "--show" && index + 1 < argc) {
            pid = static_cast<DWORD>(std::strtoul(argv[++index], nullptr, 10));
            mode = Mode::Show;
            continue;
        }
        if (argument == "--eject" && index + 1 < argc) {
            pid = static_cast<DWORD>(std::strtoul(argv[++index], nullptr, 10));
            mode = Mode::Eject;
            continue;
        }
        PrintUsage();
        return 1;
    }

    if (mode == Mode::List) {
        PrintWindows(ListWindows());
        return 0;
    }
    if (mode == Mode::Show) return Attach(pid, dllPath, true);
    if (mode == Mode::Eject) return Eject(pid);
    if (mode == Mode::Attach) {
        if (!pid) {
            PrintUsage();
            return 1;
        }
        return Attach(pid, dllPath, false);
    }

    const std::vector<WindowEntry> entries = ListWindows();
    if (entries.empty()) {
        std::printf("No visible game windows found. Start GTA VI first.\n");
        return 1;
    }
    PrintWindows(entries);
    std::printf("Select a window [1-%zu], or 0 to cancel: ", entries.size());
    int choice = 0;
    if (std::scanf("%d", &choice) != 1 || choice <= 0 ||
        static_cast<std::size_t>(choice) > entries.size()) {
        return 0;
    }
    return Attach(entries[static_cast<std::size_t>(choice - 1)].pid, dllPath, false);
}
