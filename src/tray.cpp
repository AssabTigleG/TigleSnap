#include "tray.hpp"
#include "resource.h"
#include "strutil.hpp"
#include <shellapi.h>

#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "advapi32.lib")

namespace TigleSnap {

constexpr UINT TRAY_ICON_UID = 1;
constexpr wchar_t RUN_KEY_PATH[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
constexpr wchar_t RUN_VALUE_NAME[] = L"TigleSnap";
constexpr wchar_t APP_KEY_PATH[] = L"Software\\TigleSnap";
constexpr wchar_t STARTUP_INIT_VALUE[] = L"StartupConfigured";

static bool SetStartupEnabled(bool enable) {
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, RUN_KEY_PATH, 0, KEY_SET_VALUE, &hKey) != ERROR_SUCCESS) {
        return false;
    }

    bool ok = false;
    if (!enable) {
        LSTATUS status = RegDeleteValueW(hKey, RUN_VALUE_NAME);
        ok = (status == ERROR_SUCCESS || status == ERROR_FILE_NOT_FOUND);
    } else {
        wchar_t exePath[MAX_PATH] = {};
        DWORD len = GetModuleFileNameW(nullptr, exePath, MAX_PATH);
        if (len > 0 && len < MAX_PATH) {
            wchar_t quotedPath[MAX_PATH + 4] = {};
            wsprintfW(quotedPath, L"\"%s\"", exePath);
            DWORD byteSize = static_cast<DWORD>((StrLen(quotedPath) + 1) * sizeof(wchar_t));
            ok = (RegSetValueExW(hKey, RUN_VALUE_NAME, 0, REG_SZ,
                                 reinterpret_cast<const BYTE*>(quotedPath), byteSize) == ERROR_SUCCESS);
        }
    }

    RegCloseKey(hKey);
    return ok;
}

bool IsStartupEnabled() {
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, RUN_KEY_PATH, 0, KEY_QUERY_VALUE, &hKey) != ERROR_SUCCESS) {
        return false;
    }

    DWORD type = 0;
    DWORD size = 0;
    LSTATUS status = RegQueryValueExW(hKey, RUN_VALUE_NAME, nullptr, &type, nullptr, &size);
    RegCloseKey(hKey);

    return (status == ERROR_SUCCESS && (type == REG_SZ || type == REG_EXPAND_SZ) && size > sizeof(wchar_t));
}

bool ToggleStartup() {
    return SetStartupEnabled(!IsStartupEnabled());
}

void EnsureDefaultStartup() {
    HKEY hAppKey = nullptr;
    DWORD disposition = 0;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, APP_KEY_PATH, 0, nullptr, 0,
                        KEY_QUERY_VALUE | KEY_SET_VALUE, nullptr, &hAppKey, &disposition) != ERROR_SUCCESS) {
        return;
    }

    DWORD configured = 0;
    DWORD size = sizeof(configured);
    DWORD type = 0;
    bool alreadyConfigured = (RegQueryValueExW(hAppKey, STARTUP_INIT_VALUE, nullptr, &type,
                                               reinterpret_cast<BYTE*>(&configured), &size) == ERROR_SUCCESS &&
                              type == REG_DWORD && configured == 1);

    if (!alreadyConfigured) {
        if (SetStartupEnabled(true)) {
            DWORD one = 1;
            RegSetValueExW(hAppKey, STARTUP_INIT_VALUE, 0, REG_DWORD,
                           reinterpret_cast<const BYTE*>(&one), sizeof(one));
        }
    } else if (IsStartupEnabled()) {
        // Keep the Run path current if the executable was moved
        SetStartupEnabled(true);
    }

    RegCloseKey(hAppKey);
}

static void FormatTrayTooltip(wchar_t* outTip, const wchar_t* hotkeyLabel, bool saveToDisk, bool paused) {
    const wchar_t* label = (hotkeyLabel && hotkeyLabel[0]) ? hotkeyLabel : L"Alt + 1";
    if (paused) {
        wsprintfW(outTip, L"TigleSnap (%s | Paused)", label);
    } else if (!saveToDisk) {
        wsprintfW(outTip, L"TigleSnap (%s | Clipboard Only)", label);
    } else {
        wsprintfW(outTip, L"TigleSnap (%s)", label);
    }
}

bool AddTrayIcon(HWND hwnd, const wchar_t* hotkeyLabel, bool saveToDisk, bool paused) {
    NOTIFYICONDATAW nid = { sizeof(nid) };
    nid.hWnd = hwnd;
    nid.uID = TRAY_ICON_UID;
    nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    nid.uCallbackMessage = WM_TRAYICON;

    HICON hCustomIcon = static_cast<HICON>(LoadImageW(
        GetModuleHandleW(nullptr),
        MAKEINTRESOURCEW(IDI_TIGLESNAP),
        IMAGE_ICON,
        GetSystemMetrics(SM_CXSMICON),
        GetSystemMetrics(SM_CYSMICON),
        LR_DEFAULTCOLOR));
    nid.hIcon = hCustomIcon ? hCustomIcon : LoadIconW(nullptr, IDI_APPLICATION);

    FormatTrayTooltip(nid.szTip, hotkeyLabel, saveToDisk, paused);

    return Shell_NotifyIconW(NIM_ADD, &nid) == TRUE;
}

void UpdateTrayTooltip(HWND hwnd, const wchar_t* hotkeyLabel, bool saveToDisk, bool paused) {
    NOTIFYICONDATAW nid = { sizeof(nid) };
    nid.hWnd = hwnd;
    nid.uID = TRAY_ICON_UID;
    nid.uFlags = NIF_TIP;
    FormatTrayTooltip(nid.szTip, hotkeyLabel, saveToDisk, paused);
    Shell_NotifyIconW(NIM_MODIFY, &nid);
}

void RemoveTrayIcon(HWND hwnd) {
    NOTIFYICONDATAW nid = { sizeof(nid) };
    nid.hWnd = hwnd;
    nid.uID = TRAY_ICON_UID;
    Shell_NotifyIconW(NIM_DELETE, &nid);
}

void SetTrayIconVisible(HWND hwnd, bool visible) {
    NOTIFYICONDATAW nid = { sizeof(nid) };
    nid.hWnd = hwnd;
    nid.uID = TRAY_ICON_UID;
    nid.uFlags = NIF_STATE;
    nid.dwState = visible ? 0 : NIS_HIDDEN;
    nid.dwStateMask = NIS_HIDDEN;
    Shell_NotifyIconW(NIM_MODIFY, &nid);
}

void ShowTrayMenu(HWND hwnd, const TrayMenuState& state) {
    POINT pt;
    GetCursorPos(&pt);

    // Required by Windows so the menu dismisses when clicking elsewhere
    SetForegroundWindow(hwnd);

    HMENU hMenu = CreatePopupMenu();
    if (!hMenu) {
        return;
    }

    AppendMenuW(hMenu, MF_STRING, ID_TRAY_CAPTURE_AREA, L"Select Area...");
    AppendMenuW(hMenu, MF_STRING | (state.hasLastRegion ? MF_ENABLED : MF_GRAYED),
                ID_TRAY_REPEAT_AREA, L"Repeat Last Area");
    AppendMenuW(hMenu, MF_STRING | (state.hasLastScreenshot ? MF_ENABLED : MF_GRAYED),
                ID_TRAY_OPEN_LAST, L"Open Last Screenshot");
    AppendMenuW(hMenu, MF_STRING, ID_TRAY_OPEN_FOLDER, L"Open Screenshots Folder");
    AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hMenu, MF_STRING | (state.hotkeyPaused ? MF_CHECKED : MF_UNCHECKED),
                ID_TRAY_PAUSE_HOTKEY, L"Pause Hotkey");
    AppendMenuW(hMenu, MF_STRING | (state.saveToDisk ? MF_CHECKED : MF_UNCHECKED),
                ID_TRAY_SAVE_TO_DISK, L"Save Screenshots to Disk");
    AppendMenuW(hMenu, MF_STRING | (state.clientOnly ? MF_CHECKED : MF_UNCHECKED),
                ID_TRAY_CLIENT_ONLY, L"Client Area Only");
    AppendMenuW(hMenu, MF_STRING | (state.includeCursor ? MF_CHECKED : MF_UNCHECKED),
                ID_TRAY_INCLUDE_CURSOR, L"Include Cursor");
    AppendMenuW(hMenu, MF_STRING | (state.prefixAppName ? MF_CHECKED : MF_UNCHECKED),
                ID_TRAY_PREFIX_APP, L"Prefix App Name");
    AppendMenuW(hMenu, MF_STRING | (state.playSound ? MF_CHECKED : MF_UNCHECKED),
                ID_TRAY_SOUND, L"Play Sound");
    AppendMenuW(hMenu, MF_STRING | (IsStartupEnabled() ? MF_CHECKED : MF_UNCHECKED),
                ID_TRAY_STARTUP, L"Start with Windows");
    AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hMenu, MF_STRING, ID_TRAY_RELOAD_CONFIG, L"Reload Config");
    AppendMenuW(hMenu, MF_STRING, ID_TRAY_EXIT, L"Exit TigleSnap");

    TrackPopupMenu(hMenu, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN, pt.x, pt.y, 0, hwnd, nullptr);
    PostMessageW(hwnd, WM_NULL, 0, 0);
    DestroyMenu(hMenu);
}

void ShowTrayNotification(HWND hwnd, const wchar_t* title, const wchar_t* message, DWORD infoFlags) {
    NOTIFYICONDATAW nid = { sizeof(nid) };
    nid.hWnd = hwnd;
    nid.uID = TRAY_ICON_UID;
    nid.uFlags = NIF_INFO;
    nid.dwInfoFlags = infoFlags;
    if (title) {
        StrCopy(nid.szInfoTitle, _countof(nid.szInfoTitle), title);
    }
    if (message) {
        StrCopy(nid.szInfo, _countof(nid.szInfo), message);
    }

    Shell_NotifyIconW(NIM_MODIFY, &nid);
}

} // namespace TigleSnap
