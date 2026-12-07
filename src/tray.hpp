#pragma once
#include <windows.h>

namespace TigleSnap {

constexpr UINT WM_TRAYICON = WM_APP + 1;
constexpr UINT ID_TRAY_OPEN_FOLDER = 1001;
constexpr UINT ID_TRAY_EXIT = 1002;
constexpr UINT ID_TRAY_STARTUP = 1003;
constexpr UINT ID_TRAY_SAVE_TO_DISK = 1004;
constexpr UINT ID_TRAY_OPEN_LAST = 1005;
constexpr UINT ID_TRAY_PAUSE_HOTKEY = 1006;
constexpr UINT ID_TRAY_RELOAD_CONFIG = 1007;
constexpr UINT ID_TRAY_INCLUDE_CURSOR = 1008;
constexpr UINT ID_TRAY_CLIENT_ONLY = 1009;
constexpr UINT ID_TRAY_PREFIX_APP = 1010;
constexpr UINT ID_TRAY_SOUND = 1011;
constexpr UINT ID_TRAY_CAPTURE_AREA = 1012;
constexpr UINT ID_TRAY_REPEAT_AREA = 1013;

struct TrayMenuState {
    bool saveToDisk = true;
    bool clientOnly = false;
    bool includeCursor = false;
    bool prefixAppName = true;
    bool playSound = true;
    bool hotkeyPaused = false;
    bool hasLastScreenshot = false;
    bool hasLastRegion = false;
};

bool AddTrayIcon(HWND hwnd, const wchar_t* hotkeyLabel, bool saveToDisk, bool paused);
void RemoveTrayIcon(HWND hwnd);
void SetTrayIconVisible(HWND hwnd, bool visible);
void UpdateTrayTooltip(HWND hwnd, const wchar_t* hotkeyLabel, bool saveToDisk, bool paused);
void ShowTrayMenu(HWND hwnd, const TrayMenuState& state);
void ShowTrayNotification(HWND hwnd, const wchar_t* title, const wchar_t* message, DWORD infoFlags = NIIF_INFO);
bool IsStartupEnabled();
bool ToggleStartup();
void EnsureDefaultStartup();

} // namespace TigleSnap
