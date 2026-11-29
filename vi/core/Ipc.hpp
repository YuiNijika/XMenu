#pragma once

#include <Windows.h>

#include <string>

namespace xmv::ipc {

enum class Startup : LONG {
    Starting = 0,
    Ready = 1,
    InvalidWindow = 2,
    GraphicsError = 3,
    NativeUnavailable = 4,
};

struct Session {
    ULONG_PTR gameWindow = 0;
    volatile LONG startup = static_cast<LONG>(Startup::Starting);
    volatile LONG menuVisible = 0;
    volatile LONG nativeReady = 0;
    volatile LONG nativeHandlers = 0;
    wchar_t profile[64]{};
    wchar_t message[192]{};
};

inline std::wstring Name(DWORD pid, const wchar_t* suffix) {
    return L"Local\\XMenuVI.v1." + std::to_wstring(pid) + suffix;
}

struct Handle {
    HANDLE value = nullptr;
    explicit Handle(HANDLE handle = nullptr) : value(handle) {}
    ~Handle() {
        if (value && value != INVALID_HANDLE_VALUE) CloseHandle(value);
    }
    Handle(const Handle&) = delete;
    Handle& operator=(const Handle&) = delete;
    [[nodiscard]] explicit operator bool() const {
        return value && value != INVALID_HANDLE_VALUE;
    }
};

struct SessionView {
    Session* data = nullptr;
    SessionView(HANDLE mapping, DWORD access)
        : data(static_cast<Session*>(
            MapViewOfFile(mapping, access, 0, 0, sizeof(Session)))) {}
    ~SessionView() {
        if (data) UnmapViewOfFile(data);
    }
    SessionView(const SessionView&) = delete;
    SessionView& operator=(const SessionView&) = delete;
};

} // namespace xmv::ipc
