#include "capture.hpp"
#include "strutil.hpp"
#include <dwmapi.h>

#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "user32.lib")

namespace FocusSnap {

static bool IsValidFilenameChar(wchar_t c) {
    return (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z') ||
           (c >= L'0' && c <= L'9') || c == L'-' || c == L'_';
}

static void GetSanitizedProcessName(HWND hwnd, wchar_t* outName, size_t outCount) {
    if (!outName || outCount == 0) return;
    outName[0] = L'\0';

    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (pid == 0) return;

    HANDLE hProc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!hProc) return;

    wchar_t exePath[MAX_PATH] = {};
    DWORD size = MAX_PATH;
    if (QueryFullProcessImageNameW(hProc, 0, exePath, &size)) {
        const wchar_t* base = StrFindLast(exePath, L'\\');
        base = base ? (base + 1) : exePath;

        const wchar_t* dot = StrFindLast(base, L'.');
        size_t len = dot ? static_cast<size_t>(dot - base) : StrLen(base);
        if (len >= outCount) len = outCount - 1;

        size_t j = 0;
        for (size_t i = 0; i < len; ++i) {
            wchar_t c = base[i];
            if (IsValidFilenameChar(c)) {
                outName[j++] = (c >= L'A' && c <= L'Z') ? static_cast<wchar_t>(c - L'A' + L'a') : c;
            } else if (c == L' ' && j > 0 && outName[j - 1] != L'_') {
                outName[j++] = L'_';
            }
        }
        outName[j] = L'\0';
    }

    CloseHandle(hProc);
}

static bool IsShellOrDesktopWindow(HWND hwnd) {
    if (hwnd == GetDesktopWindow() || hwnd == GetShellWindow()) {
        return true;
    }

    wchar_t className[64] = {};
    if (GetClassNameW(hwnd, className, _countof(className)) > 0) {
        static const wchar_t* const kShellClasses[] = {
            L"Shell_TrayWnd",
            L"Progman",
            L"WorkerW"
        };
        for (const wchar_t* shellClass : kShellClasses) {
            if (StrEq(className, shellClass)) {
                return true;
            }
        }
    }
    return false;
}

static bool GetVisualWindowRect(HWND hwnd, RECT* outRect) {
    if (SUCCEEDED(DwmGetWindowAttribute(hwnd, DWMWA_EXTENDED_FRAME_BOUNDS, outRect, sizeof(*outRect)))) {
        return true;
    }
    return GetWindowRect(hwnd, outRect) == TRUE;
}

static bool IsWindowOccluded(HWND hwnd, const RECT& targetRect) {
    for (HWND curr = GetWindow(hwnd, GW_HWNDPREV); curr != nullptr; curr = GetWindow(curr, GW_HWNDPREV)) {
        if (!IsWindowVisible(curr) || IsIconic(curr)) {
            continue;
        }

        DWORD cloaked = 0;
        if (SUCCEEDED(DwmGetWindowAttribute(curr, DWMWA_CLOAKED, &cloaked, sizeof(cloaked))) && cloaked != 0) {
            continue;
        }

        RECT otherRect = {};
        if (!GetVisualWindowRect(curr, &otherRect)) {
            continue;
        }

        RECT overlap = {};
        if (IntersectRect(&overlap, &targetRect, &otherRect)) {
            return true;
        }
    }
    return false;
}

static bool CaptureViaPrintWindow(HWND hwnd, HDC hdcScreen, HDC hdcDest, const RECT& targetRect) {
    RECT winRect = {};
    if (!GetWindowRect(hwnd, &winRect)) {
        return false;
    }

    int winW = winRect.right - winRect.left;
    int winH = winRect.bottom - winRect.top;
    if (winW <= 0 || winH <= 0) {
        return false;
    }

    HDC hdcFull = CreateCompatibleDC(hdcScreen);
    if (!hdcFull) {
        return false;
    }

    HBITMAP hbmFull = CreateCompatibleBitmap(hdcScreen, winW, winH);
    if (!hbmFull) {
        DeleteDC(hdcFull);
        return false;
    }

    HGDIOBJ hOldFull = SelectObject(hdcFull, hbmFull);
    BOOL printed = PrintWindow(hwnd, hdcFull, PW_RENDERFULLCONTENT);
    BOOL copied = FALSE;
    if (printed) {
        int srcX = targetRect.left - winRect.left;
        int srcY = targetRect.top - winRect.top;
        int width = targetRect.right - targetRect.left;
        int height = targetRect.bottom - targetRect.top;
        copied = BitBlt(hdcDest, 0, 0, width, height, hdcFull, srcX, srcY, SRCCOPY);
    }

    SelectObject(hdcFull, hOldFull);
    DeleteObject(hbmFull);
    DeleteDC(hdcFull);
    return copied == TRUE;
}

static bool GetClientScreenRect(HWND hwnd, RECT* outRect) {
    RECT rc = {};
    if (!GetClientRect(hwnd, &rc)) {
        return false;
    }
    POINT tl = { rc.left, rc.top };
    POINT br = { rc.right, rc.bottom };
    if (!ClientToScreen(hwnd, &tl) || !ClientToScreen(hwnd, &br)) {
        return false;
    }
    outRect->left = tl.x;
    outRect->top = tl.y;
    outRect->right = br.x;
    outRect->bottom = br.y;
    return (outRect->right > outRect->left && outRect->bottom > outRect->top);
}

void OverlayMouseCursor(HDC hdcDest, const RECT& targetRect) {
    CURSORINFO ci = { sizeof(ci) };
    if (!GetCursorInfo(&ci) || !(ci.flags & CURSOR_SHOWING) || !ci.hCursor) {
        return;
    }

    ICONINFO ii = {};
    LONG hotX = 0;
    LONG hotY = 0;
    if (GetIconInfo(ci.hCursor, &ii)) {
        hotX = static_cast<LONG>(ii.xHotspot);
        hotY = static_cast<LONG>(ii.yHotspot);
        if (ii.hbmMask) DeleteObject(ii.hbmMask);
        if (ii.hbmColor) DeleteObject(ii.hbmColor);
    }

    int drawX = ci.ptScreenPos.x - targetRect.left - hotX;
    int drawY = ci.ptScreenPos.y - targetRect.top - hotY;
    int width = targetRect.right - targetRect.left;
    int height = targetRect.bottom - targetRect.top;

    if (drawX > -64 && drawY > -64 && drawX < width && drawY < height) {
        DrawIconEx(hdcDest, drawX, drawY, ci.hCursor, 0, 0, 0, nullptr, DI_NORMAL);
    }
}

CaptureResult CaptureFocusedWindow(bool clientOnly, bool includeCursor) {
    CaptureResult result;

    HWND hwnd = GetForegroundWindow();
    if (!hwnd || !IsWindow(hwnd)) {
        return result;
    }

    if (IsIconic(hwnd) || IsShellOrDesktopWindow(hwnd)) {
        return result;
    }

    RECT rect = {};
    bool gotRect = clientOnly ? GetClientScreenRect(hwnd, &rect) : false;
    if (!gotRect && !GetVisualWindowRect(hwnd, &rect)) {
        return result;
    }

    // Clamp bounds to the target monitor to avoid off-screen padding on maximized/snapped windows
    HMONITOR hMon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi = { sizeof(mi) };
    if (hMon && GetMonitorInfoW(hMon, &mi)) {
        IntersectRect(&rect, &rect, &mi.rcMonitor);
    }

    int width = rect.right - rect.left;
    int height = rect.bottom - rect.top;
    if (width <= 0 || height <= 0) {
        return result;
    }

    HDC hdcScreen = GetDC(NULL);
    if (!hdcScreen) {
        return result;
    }

    HDC hdcMem = CreateCompatibleDC(hdcScreen);
    if (!hdcMem) {
        ReleaseDC(NULL, hdcScreen);
        return result;
    }

    HBITMAP hbm = CreateCompatibleBitmap(hdcScreen, width, height);
    if (!hbm) {
        DeleteDC(hdcMem);
        ReleaseDC(NULL, hdcScreen);
        return result;
    }

    HGDIOBJ hOld = SelectObject(hdcMem, hbm);
    bool captured = false;

    if (IsWindowOccluded(hwnd, rect)) {
        captured = CaptureViaPrintWindow(hwnd, hdcScreen, hdcMem, rect);
    }

    if (!captured) {
        // SRCCOPY | CAPTUREBLT ensures layered/transparent/composited windows are captured accurately
        captured = (BitBlt(hdcMem, 0, 0, width, height, hdcScreen, rect.left, rect.top, SRCCOPY | CAPTUREBLT) == TRUE);
    }

    if (captured && includeCursor) {
        OverlayMouseCursor(hdcMem, rect);
    }

    SelectObject(hdcMem, hOld);
    DeleteDC(hdcMem);
    ReleaseDC(NULL, hdcScreen);

    if (!captured) {
        DeleteObject(hbm);
        result.captureFailed = true;
        return result;
    }

    GetSanitizedProcessName(hwnd, result.appName, _countof(result.appName));
    result.hBitmap = hbm;
    result.rect = rect;
    result.success = true;
    return result;
}

} // namespace FocusSnap
