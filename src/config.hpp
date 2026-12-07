#pragma once
#include <windows.h>

namespace FocusSnap {

enum class VisualFeedback {
    None,
    Flash,
    Balloon
};

struct AppConfig {
    UINT hotkeyModifiers = MOD_ALT;
    UINT hotkeyVk = '1';
    wchar_t hotkeyLabel[64] = L"Alt + 1";
    UINT areaHotkeyModifiers = MOD_ALT;
    UINT areaHotkeyVk = '2';
    wchar_t areaHotkeyLabel[64] = L"Alt + 2";
    UINT repeatHotkeyModifiers = MOD_ALT;
    UINT repeatHotkeyVk = '3';
    wchar_t repeatHotkeyLabel[64] = L"Alt + 3";
    wchar_t saveFolder[MAX_PATH] = {};
    wchar_t imageFormat[8] = L"png";
    bool playSound = true;
    bool prefixAppName = true;
    bool saveToFile = true;
    bool clientOnly = false;
    bool includeCursor = false;
    VisualFeedback visualFeedback = VisualFeedback::Flash;
};

// Loads optional FocusSnap.ini from the same directory as the executable.
// Defaults are preserved if the file or any key is absent.
void LoadConfig(AppConfig* cfg);

// Persists a boolean setting under [FocusSnap] in FocusSnap.ini.
bool SaveConfigBool(const wchar_t* key, bool value);

} // namespace FocusSnap
