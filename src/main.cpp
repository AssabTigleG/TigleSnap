#include <windows.h>
#include <shellapi.h>

#include "capture.hpp"
#include "clipboard.hpp"
#include "config.hpp"
#include "region.hpp"
#include "resource.h"
#include "storage.hpp"
#include "strutil.hpp"
#include "tray.hpp"

namespace {

constexpr int HOTKEY_ID = 101;
constexpr int AREA_HOTKEY_ID = 102;
constexpr int REPEAT_HOTKEY_ID = 103;
constexpr UINT_PTR FLASH_TIMER_ID = 1;
constexpr wchar_t CLASS_NAME[] = L"FocusSnapMessageWindowClass";

FocusSnap::AppConfig g_config;
bool g_hotkeyPaused = false;
wchar_t g_lastSavedPath[MAX_PATH] = {};
RECT g_lastRegionRect = {};
bool g_hasLastRegion = false;

void OpenScreenshotsFolder() {
    wchar_t folder[MAX_PATH] = {};
    if (FocusSnap::GetScreenshotsDirectory(folder, MAX_PATH, g_config.saveFolder)) {
        ShellExecuteW(nullptr, L"open", folder, nullptr, nullptr, SW_SHOWNORMAL);
    }
}

bool RegisterSingleHotkey(HWND hwnd, int id, UINT mods, UINT vk, const wchar_t* label, bool showWarningOnFail) {
    UnregisterHotKey(hwnd, id);

    UINT fsModifiers = mods;
#if defined(MOD_NOREPEAT)
    fsModifiers |= MOD_NOREPEAT;
#endif

    BOOL ok = RegisterHotKey(hwnd, id, fsModifiers, vk);
    if (!ok) {
        ok = RegisterHotKey(hwnd, id, mods, vk);
    }

    if (!ok && showWarningOnFail) {
        wchar_t msg[192] = {};
        wsprintfW(msg, L"Could not register hotkey [%s]. Another application is likely using it.", label);
        MessageBoxW(nullptr, msg, L"FocusSnap Warning", MB_ICONWARNING | MB_OK);
    }

    return ok == TRUE;
}

void RegisterAllHotkeys(HWND hwnd, bool showWarningOnFail) {
    RegisterSingleHotkey(hwnd, HOTKEY_ID, g_config.hotkeyModifiers, g_config.hotkeyVk,
                         g_config.hotkeyLabel, showWarningOnFail);
    RegisterSingleHotkey(hwnd, AREA_HOTKEY_ID, g_config.areaHotkeyModifiers, g_config.areaHotkeyVk,
                         g_config.areaHotkeyLabel, showWarningOnFail);
    RegisterSingleHotkey(hwnd, REPEAT_HOTKEY_ID, g_config.repeatHotkeyModifiers, g_config.repeatHotkeyVk,
                         g_config.repeatHotkeyLabel, showWarningOnFail);
}

void UnregisterAllHotkeys(HWND hwnd) {
    UnregisterHotKey(hwnd, HOTKEY_ID);
    UnregisterHotKey(hwnd, AREA_HOTKEY_ID);
    UnregisterHotKey(hwnd, REPEAT_HOTKEY_ID);
}

void ProcessCaptureResult(HWND hwnd, const FocusSnap::CaptureResult& cap) {
    if (cap.success && cap.hBitmap) {
        // 1. Copy to clipboard
        bool copied = FocusSnap::CopyBitmapToClipboard(hwnd, cap.hBitmap);

        // 2. Save to configured folder (if enabled)
        bool saved = true;
        wchar_t savePath[MAX_PATH] = {};
        if (g_config.saveToFile) {
            const wchar_t* prefix = g_config.prefixAppName ? cap.appName : nullptr;
            saved = FocusSnap::GenerateScreenshotFilePath(
                        savePath, MAX_PATH, g_config.saveFolder, g_config.imageFormat, prefix) &&
                    FocusSnap::SaveBitmapToFile(cap.hBitmap, savePath, g_config.imageFormat);
            if (saved) {
                FocusSnap::StrCopy(g_lastSavedPath, MAX_PATH, savePath);
            }
        }

        DeleteObject(cap.hBitmap);

        // 3. Feedback or error notification
        if (!copied && !saved) {
            FocusSnap::ShowTrayNotification(
                hwnd, L"FocusSnap Error", L"Failed to save screenshot and copy to clipboard.", NIIF_ERROR);
        } else if (!saved) {
            FocusSnap::ShowTrayNotification(
                hwnd, L"FocusSnap Warning", L"Copied to clipboard, but failed to save screenshot file.", NIIF_WARNING);
        } else if (!copied) {
            const wchar_t* msg = g_config.saveToFile
                ? L"Saved screenshot, but failed to copy to clipboard."
                : L"Failed to copy screenshot to clipboard.";
            FocusSnap::ShowTrayNotification(hwnd, L"FocusSnap Warning", msg, NIIF_WARNING);
        } else {
            if (g_config.playSound) {
                MessageBeep(MB_OK);
            }
            if (g_config.visualFeedback == FocusSnap::VisualFeedback::Flash) {
                FocusSnap::SetTrayIconVisible(hwnd, false);
                SetTimer(hwnd, FLASH_TIMER_ID, 180, nullptr);
            } else if (g_config.visualFeedback == FocusSnap::VisualFeedback::Balloon) {
                FocusSnap::ShowTrayNotification(
                    hwnd, L"FocusSnap", L"Screenshot saved and copied to clipboard.", NIIF_INFO);
            }
        }

        // Trim working set after capture to maintain minimal RAM footprint
        SetProcessWorkingSetSize(GetCurrentProcess(), static_cast<SIZE_T>(-1), static_cast<SIZE_T>(-1));
    } else if (cap.captureFailed) {
        FocusSnap::ShowTrayNotification(
            hwnd, L"FocusSnap Warning",
            L"Failed to capture focused window (it may be elevated or protected).", NIIF_WARNING);
    }
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
        case WM_HOTKEY: {
            if (wParam == HOTKEY_ID) {
                ProcessCaptureResult(hwnd, FocusSnap::CaptureFocusedWindow(g_config.clientOnly, g_config.includeCursor));
            } else if (wParam == AREA_HOTKEY_ID) {
                FocusSnap::CaptureResult cap = FocusSnap::CaptureSelectedRegion(g_config.includeCursor);
                if (cap.success) {
                    g_lastRegionRect = cap.rect;
                    g_hasLastRegion = true;
                }
                ProcessCaptureResult(hwnd, cap);
            } else if (wParam == REPEAT_HOTKEY_ID) {
                if (g_hasLastRegion) {
                    ProcessCaptureResult(hwnd, FocusSnap::CaptureRegionRect(g_lastRegionRect, g_config.includeCursor));
                } else {
                    FocusSnap::ShowTrayNotification(
                        hwnd, L"FocusSnap", L"No region selected yet. Press Alt + 2 or use Select Area first.", NIIF_INFO);
                }
            }
            return 0;
        }

        case WM_TIMER: {
            if (wParam == FLASH_TIMER_ID) {
                KillTimer(hwnd, FLASH_TIMER_ID);
                FocusSnap::SetTrayIconVisible(hwnd, true);
            }
            return 0;
        }

        case FocusSnap::WM_TRAYICON: {
            if (lParam == WM_RBUTTONUP || lParam == WM_CONTEXTMENU) {
                FocusSnap::TrayMenuState state = {
                    g_config.saveToFile,
                    g_config.clientOnly,
                    g_config.includeCursor,
                    g_config.prefixAppName,
                    g_config.playSound,
                    g_hotkeyPaused,
                    g_lastSavedPath[0] != L'\0',
                    g_hasLastRegion
                };
                FocusSnap::ShowTrayMenu(hwnd, state);
            } else if (lParam == WM_LBUTTONDBLCLK) {
                OpenScreenshotsFolder();
            }
            return 0;
        }

        case WM_COMMAND: {
            switch (LOWORD(wParam)) {
                case FocusSnap::ID_TRAY_CAPTURE_AREA: {
                    FocusSnap::CaptureResult cap = FocusSnap::CaptureSelectedRegion(g_config.includeCursor);
                    if (cap.success) {
                        g_lastRegionRect = cap.rect;
                        g_hasLastRegion = true;
                    }
                    ProcessCaptureResult(hwnd, cap);
                    break;
                }
                case FocusSnap::ID_TRAY_REPEAT_AREA: {
                    if (g_hasLastRegion) {
                        ProcessCaptureResult(hwnd, FocusSnap::CaptureRegionRect(g_lastRegionRect, g_config.includeCursor));
                    }
                    break;
                }
                case FocusSnap::ID_TRAY_OPEN_LAST: {
                    if (g_lastSavedPath[0] != L'\0') {
                        ShellExecuteW(nullptr, L"open", g_lastSavedPath, nullptr, nullptr, SW_SHOWNORMAL);
                    }
                    break;
                }
                case FocusSnap::ID_TRAY_OPEN_FOLDER: {
                    OpenScreenshotsFolder();
                    break;
                }
                case FocusSnap::ID_TRAY_PAUSE_HOTKEY: {
                    g_hotkeyPaused = !g_hotkeyPaused;
                    if (g_hotkeyPaused) {
                        UnregisterAllHotkeys(hwnd);
                    } else {
                        RegisterAllHotkeys(hwnd, true);
                    }
                    FocusSnap::UpdateTrayTooltip(hwnd, g_config.hotkeyLabel, g_config.saveToFile, g_hotkeyPaused);
                    break;
                }
                case FocusSnap::ID_TRAY_SAVE_TO_DISK: {
                    g_config.saveToFile = !g_config.saveToFile;
                    FocusSnap::SaveConfigBool(L"SaveToFile", g_config.saveToFile);
                    FocusSnap::UpdateTrayTooltip(hwnd, g_config.hotkeyLabel, g_config.saveToFile, g_hotkeyPaused);
                    break;
                }
                case FocusSnap::ID_TRAY_INCLUDE_CURSOR: {
                    g_config.includeCursor = !g_config.includeCursor;
                    FocusSnap::SaveConfigBool(L"IncludeCursor", g_config.includeCursor);
                    break;
                }
                case FocusSnap::ID_TRAY_CLIENT_ONLY: {
                    g_config.clientOnly = !g_config.clientOnly;
                    FocusSnap::SaveConfigBool(L"ClientOnly", g_config.clientOnly);
                    break;
                }
                case FocusSnap::ID_TRAY_PREFIX_APP: {
                    g_config.prefixAppName = !g_config.prefixAppName;
                    FocusSnap::SaveConfigBool(L"PrefixAppName", g_config.prefixAppName);
                    break;
                }
                case FocusSnap::ID_TRAY_SOUND: {
                    g_config.playSound = !g_config.playSound;
                    FocusSnap::SaveConfigBool(L"Sound", g_config.playSound);
                    break;
                }
                case FocusSnap::ID_TRAY_STARTUP: {
                    FocusSnap::ToggleStartup();
                    break;
                }
                case FocusSnap::ID_TRAY_RELOAD_CONFIG: {
                    FocusSnap::LoadConfig(&g_config);
                    if (!g_hotkeyPaused) {
                        RegisterAllHotkeys(hwnd, true);
                    }
                    FocusSnap::UpdateTrayTooltip(hwnd, g_config.hotkeyLabel, g_config.saveToFile, g_hotkeyPaused);
                    FocusSnap::ShowTrayNotification(hwnd, L"FocusSnap", L"Configuration reloaded.", NIIF_INFO);
                    break;
                }
                case FocusSnap::ID_TRAY_EXIT: {
                    DestroyWindow(hwnd);
                    break;
                }
            }
            return 0;
        }

        case WM_DESTROY: {
            FocusSnap::RemoveTrayIcon(hwnd);
            UnregisterAllHotkeys(hwnd);
            PostQuitMessage(0);
            return 0;
        }
    }

    return DefWindowProcW(hwnd, uMsg, wParam, lParam);
}

} // namespace

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int) {
    // 1. Enable per-monitor V2 DPI awareness for 1:1 pixel coordinate matching
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    // 2. Enforce single instance via named mutex
    HANDLE hMutex = CreateMutexW(nullptr, TRUE, L"Local\\FocusSnap_SingleInstance_Mutex");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        MessageBoxW(nullptr,
                    L"FocusSnap is already running in the system tray.\nPress Alt + 1 to capture the focused window.",
                    L"FocusSnap",
                    MB_ICONINFORMATION | MB_OK);
        if (hMutex) {
            CloseHandle(hMutex);
        }
        return 0;
    }

    // 3. Load optional FocusSnap.ini configuration
    FocusSnap::LoadConfig(&g_config);

    // 4. Register hidden window class
    WNDCLASSEXW wc = { sizeof(wc) };
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hIcon = LoadIconW(hInstance, MAKEINTRESOURCEW(IDI_FOCUSSNAP));
    wc.hIconSm = wc.hIcon;
    wc.lpszClassName = CLASS_NAME;
    if (!RegisterClassExW(&wc)) {
        CloseHandle(hMutex);
        return 1;
    }

    // 5. Create hidden message window (WS_POPUP without WS_VISIBLE ensures it stays completely hidden)
    HWND hwnd = CreateWindowExW(0, CLASS_NAME, L"FocusSnap", WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, hInstance, nullptr);
    if (!hwnd) {
        CloseHandle(hMutex);
        return 1;
    }

    // 6. Register global hotkeys (default Alt + 1 for window, Alt + 2 for region)
    RegisterAllHotkeys(hwnd, true);

    // 7. Enable Start with Windows on first launch and add tray icon
    FocusSnap::EnsureDefaultStartup();
    FocusSnap::AddTrayIcon(hwnd, g_config.hotkeyLabel, g_config.saveToFile, g_hotkeyPaused);

    // Shed startup working set memory to maintain minimal RAM footprint
    SetProcessWorkingSetSize(GetCurrentProcess(), static_cast<SIZE_T>(-1), static_cast<SIZE_T>(-1));

    // 8. Blocking event loop (0% idle CPU)
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    // 9. Cleanup
    if (hMutex) {
        ReleaseMutex(hMutex);
        CloseHandle(hMutex);
    }

    return static_cast<int>(msg.wParam);
}

extern "C" void WINAPI wWinMainCRTStartup() {
    int exitCode = wWinMain(GetModuleHandleW(nullptr), nullptr, nullptr, SW_SHOWDEFAULT);
    ExitProcess(static_cast<UINT>(exitCode));
}
