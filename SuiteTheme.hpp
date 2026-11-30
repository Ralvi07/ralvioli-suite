#pragma once

#include <windows.h>
#include <commctrl.h>
#include <iterator>
#include "SuiteThemeResource.h"
#include "WindowsCompat.hpp"

namespace suiteTheme {

inline constexpr COLORREF background = RGB(24, 26, 30);
inline constexpr COLORREF surface = RGB(33, 36, 42);
inline constexpr COLORREF control = RGB(47, 51, 60);
inline constexpr COLORREF text = RGB(236, 239, 244);
inline constexpr COLORREF muted = RGB(153, 163, 177);
inline constexpr COLORREF border = RGB(97, 109, 127);
inline constexpr COLORREF selection = RGB(43, 76, 119);
inline constexpr COLORREF error = RGB(255, 150, 150);
inline constexpr COLORREF layerColors[] = {
    RGB(136, 194, 255), error, RGB(135, 223, 162),
    RGB(255, 183, 117), RGB(218, 166, 255), RGB(111, 220, 229)
};

enum class Mode : DWORD { System, Dark, Light };
inline constexpr const wchar_t* labels[] = {L"System theme", L"Dark mode", L"Light mode"};
inline Mode mode = Mode::System;
inline bool dark = false;
inline const wchar_t* settingsKey = nullptr;

inline bool isDark() {
    if (mode != Mode::System) return mode == Mode::Dark;
    DWORD light = 1;
    DWORD size = sizeof(light);
    return winCompat::readRegistry(
        LR"(Software\Microsoft\Windows\CurrentVersion\Themes\Personalize)",
        L"AppsUseLightTheme", REG_DWORD, &light, &size) == ERROR_SUCCESS && !light;
}

inline void load(const wchar_t* key) {
    settingsKey = key;
    DWORD value = 0;
    DWORD size = sizeof(value);
    if (winCompat::readRegistry(key, L"Theme", REG_DWORD, &value, &size) == ERROR_SUCCESS &&
        value < std::size(labels)) mode = static_cast<Mode>(value);
    dark = isDark();
}

inline HBRUSH brush(HDC dc, COLORREF color) {
    SetDCBrushColor(dc, color);
    return static_cast<HBRUSH>(GetStockObject(DC_BRUSH));
}

inline LRESULT colors(HDC dc, COLORREF fill, COLORREF foreground = text) {
    SetTextColor(dc, foreground);
    SetBkColor(dc, fill);
    return reinterpret_cast<LRESULT>(brush(dc, fill));
}

inline void titleBar(HWND hwnd) {
    using SetAttribute = HRESULT (WINAPI*)(HWND, DWORD, LPCVOID, DWORD);
    static const auto setAttribute = [] {
        const auto dll = winCompat::loadSystemLibrary(L"dwmapi.dll");
        return dll ? reinterpret_cast<SetAttribute>(GetProcAddress(dll, "DwmSetWindowAttribute")) : nullptr;
    }();
    if (setAttribute) {
        const BOOL enabled = dark;
        setAttribute(hwnd, 20, &enabled, sizeof(enabled));
    }
}

inline void refresh(HWND hwnd) {
    dark = isDark();
    titleBar(hwnd);
    RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN);
}

inline LRESULT CALLBACK buttonProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR) {
    if (!dark) return DefSubclassProc(hwnd, msg, wp, lp);
    if (msg == WM_ERASEBKGND) return 1;
    if (msg == WM_PAINT) {
        PAINTSTRUCT paint;
        HDC dc = BeginPaint(hwnd, &paint);
        RECT rect;
        GetClientRect(hwnd, &rect);
        const auto state = SendMessageW(hwnd, BM_GETSTATE, 0, 0);
        FillRect(dc, &rect, brush(dc, (state & (BST_PUSHED | BST_CHECKED)) ? selection : control));
        FrameRect(dc, &rect, brush(dc, border));
        SetTextColor(dc, IsWindowEnabled(hwnd) ? text : muted);
        SetBkMode(dc, TRANSPARENT);
        SelectObject(dc, reinterpret_cast<HFONT>(SendMessageW(hwnd, WM_GETFONT, 0, 0)));
        wchar_t caption[128]{};
        GetWindowTextW(hwnd, caption, static_cast<int>(std::size(caption)));
        DrawTextW(dc, caption, -1, &rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        if (GetFocus() == hwnd && !(SendMessageW(hwnd, WM_QUERYUISTATE, 0, 0) & UISF_HIDEFOCUS)) {
            InflateRect(&rect, -3, -3);
            DrawFocusRect(dc, &rect);
        }
        EndPaint(hwnd, &paint);
        return 0;
    }
    const auto result = DefSubclassProc(hwnd, msg, wp, lp);
    switch (msg) {
        case BM_SETSTATE: case BM_SETCHECK: case BM_SETSTYLE:
        case WM_ENABLE: case WM_SETTEXT: case WM_SETFOCUS: case WM_KILLFOCUS: case WM_UPDATEUISTATE:
            InvalidateRect(hwnd, nullptr, FALSE);
            break;
    }
    return result;
}

inline BOOL CALLBACK installButton(HWND child, LPARAM) {
    wchar_t name[16]{};
    GetClassNameW(child, name, static_cast<int>(std::size(name)));
    if (lstrcmpiW(name, L"Button") == 0) SetWindowSubclass(child, buttonProc, 1, 0);
    return TRUE;
}

inline bool drawCombo(const DRAWITEMSTRUCT& item) {
    if (item.CtlType != ODT_COMBOBOX) return false;
    const bool selected = (item.itemState & ODS_SELECTED) != 0;
    auto dc = item.hDC;
    const int saved = SaveDC(dc);
    FillRect(dc, &item.rcItem, dark ? brush(dc, selected ? selection : surface)
                                  : GetSysColorBrush(selected ? COLOR_HIGHLIGHT : COLOR_WINDOW));
    SetTextColor(dc, dark ? ((item.itemState & ODS_DISABLED) ? muted : text)
                          : GetSysColor(selected ? COLOR_HIGHLIGHTTEXT : COLOR_WINDOWTEXT));
    SetBkMode(dc, TRANSPARENT);
    if (item.itemID != static_cast<UINT>(-1)) {
        wchar_t label[128]{};
        SendMessageW(item.hwndItem, CB_GETLBTEXT, item.itemID, reinterpret_cast<LPARAM>(label));
        RECT bounds = item.rcItem;
        bounds.left += 4;
        DrawTextW(dc, label, -1, &bounds, DT_NOPREFIX | DT_SINGLELINE | DT_VCENTER);
    }
    if ((item.itemState & ODS_FOCUS) && !(item.itemState & ODS_NOFOCUSRECT)) DrawFocusRect(dc, &item.rcItem);
    RestoreDC(dc, saved);
    return true;
}

inline INT_PTR CALLBACK configuration(HWND dialog, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_INITDIALOG: {
            titleBar(dialog);
            EnumChildWindows(dialog, installButton, 0);
            HWND combo = GetDlgItem(dialog, IDC_SUITE_THEME);
            RECT item{0, 0, 0, 11};
            MapDialogRect(dialog, &item);
            SendMessageW(combo, CB_SETITEMHEIGHT, 0, item.bottom);
            SendMessageW(combo, CB_SETITEMHEIGHT, static_cast<WPARAM>(-1), item.bottom);
            for (const auto* label : labels)
                SendMessageW(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label));
            SendMessageW(combo, CB_SETCURSEL, static_cast<DWORD>(mode), 0);
            return TRUE;
        }
        case WM_SETTINGCHANGE:
            if (mode == Mode::System) refresh(dialog);
            return FALSE;
        case WM_DRAWITEM:
            return drawCombo(*reinterpret_cast<DRAWITEMSTRUCT*>(lp));
        case WM_CTLCOLORDLG:
        case WM_CTLCOLORSTATIC:
            if (dark) return colors(reinterpret_cast<HDC>(wp), background);
            return FALSE;
        case WM_CTLCOLORLISTBOX:
            if (dark) return colors(reinterpret_cast<HDC>(wp), surface);
            return FALSE;
        case WM_COMMAND:
            if (LOWORD(wp) == IDOK) {
                const auto index = SendDlgItemMessageW(dialog, IDC_SUITE_THEME, CB_GETCURSEL, 0, 0);
                if (index < 0 || index >= static_cast<LRESULT>(std::size(labels))) return TRUE;
                const DWORD value = static_cast<DWORD>(index);
                if (winCompat::writeRegistry(settingsKey, L"Theme", REG_DWORD, &value, sizeof(value)) != ERROR_SUCCESS) {
                    MessageBoxW(dialog, L"Could not save the theme preference.", L"Configuration", MB_OK | MB_ICONWARNING);
                    return TRUE;
                }
                mode = static_cast<Mode>(value);
                refresh(GetWindow(dialog, GW_OWNER));
                EndDialog(dialog, IDOK);
                return TRUE;
            }
            if (LOWORD(wp) == IDCANCEL) {
                EndDialog(dialog, IDCANCEL);
                return TRUE;
            }
            return FALSE;
    }
    return FALSE;
}

} // namespace suiteTheme
