#pragma once
#include <windows.h>

namespace TigleSnap {

struct CaptureResult {
    HBITMAP hBitmap = nullptr;
    RECT rect = {0, 0, 0, 0};
    wchar_t appName[64] = {};
    bool success = false;
    bool captureFailed = false;
};

// Composites the current mouse cursor onto hdcDest relative to targetRect.
void OverlayMouseCursor(HDC hdcDest, const RECT& targetRect);

// Captures the currently active foreground window using DWM extended frame bounds (or client area only).
CaptureResult CaptureFocusedWindow(bool clientOnly = false, bool includeCursor = false);

} // namespace TigleSnap
