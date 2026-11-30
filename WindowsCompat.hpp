#pragma once

#include <windows.h>
#include <atomic>
#include <string>

namespace winCompat {

inline LONG readRegistry(const wchar_t* path, const wchar_t* name, DWORD expectedType,
                         void* data, DWORD* size) {
    HKEY key = nullptr;
    auto result = RegOpenKeyExW(HKEY_CURRENT_USER, path, 0, KEY_QUERY_VALUE, &key);
    if (result != ERROR_SUCCESS) return result;
    DWORD type = 0;
    const DWORD capacity = *size;
    result = RegQueryValueExW(key, name, nullptr, &type, static_cast<BYTE*>(data), size);
    RegCloseKey(key);
    if (result != ERROR_SUCCESS) return result;
    if (type != expectedType) return ERROR_INVALID_DATA;
    if (type == REG_SZ) {
        if (*size % sizeof(wchar_t) != 0) return ERROR_INVALID_DATA;
        auto* string = static_cast<wchar_t*>(data);
        const auto length = *size / sizeof(wchar_t);
        if (!length || string[length - 1] != L'\0') {
            if (capacity - *size < sizeof(wchar_t)) return ERROR_MORE_DATA;
            string[length] = L'\0';
        }
    }
    return ERROR_SUCCESS;
}

inline LONG writeRegistry(const wchar_t* path, const wchar_t* name, DWORD type,
                          const void* data, DWORD size) {
    HKEY key = nullptr;
    auto result = RegCreateKeyExW(HKEY_CURRENT_USER, path, 0, nullptr, 0, KEY_SET_VALUE, nullptr, &key, nullptr);
    if (result != ERROR_SUCCESS) return result;
    result = RegSetValueExW(key, name, 0, type, static_cast<const BYTE*>(data), size);
    RegCloseKey(key);
    return result;
}

inline HMODULE loadSystemLibrary(const wchar_t* name) {
    wchar_t directory[MAX_PATH];
    const UINT length = GetSystemDirectoryW(directory, MAX_PATH);
    if (!length || length >= MAX_PATH) return nullptr;
    return LoadLibraryW((std::wstring(directory, length) + L"\\" + name).c_str());
}

inline HMODULE loadApplicationLibrary(const wchar_t* name) {
    wchar_t executable[32768];
    const DWORD length = GetModuleFileNameW(nullptr, executable, 32768);
    if (!length || length >= 32768) return nullptr;
    std::wstring path(executable, length);
    path.resize(path.find_last_of(L'\\') + 1);
    path += name;
    return LoadLibraryW(path.c_str());
}

inline ULONGLONG ticks() {
    using Tick64 = ULONGLONG (WINAPI*)();
    static const auto native = reinterpret_cast<Tick64>(
        GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "GetTickCount64"));
    if (native) return native();
    static std::atomic<ULONGLONG> previous{GetTickCount()};
    auto last = previous.load(std::memory_order_relaxed);
    for (;;) {
        const auto now = GetTickCount();
        auto extended = (last & ~0xffffffffULL) | now;
        if (now < static_cast<DWORD>(last)) extended += 1ULL << 32;
        if (previous.compare_exchange_weak(last, extended, std::memory_order_relaxed)) return extended;
    }
}

} // namespace winCompat
