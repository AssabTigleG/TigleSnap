#include "region.hpp"
#include "strutil.hpp"

#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "msimg32.lib")

namespace FocusSnap {

namespace {

struct RegionOverlayState {
    HBITMAP hbmScreen = nullptr;
    HBITMAP hbmDim = nullptr;
    int vx = 0;
    int vy = 0;
    int vw = 0;
    int vh = 0;
    POINT startPt = {};
    POINT currPt = {};
    bool dragging = false;
    bool accepted = false;
    bool done = false;
};

static RECT NormalizeRect(POINT a, POINT b) {
    RECT r;
    r.left = (a.x < b.x) ? a.x : b.x;
    r.top = (a.y < b.y) ? a.y : b.y;
    r.right = (a.x > b.x) ? a.x : b.x;
    r.bottom = (a.y > b.y) ? a.y : b.y;
    return r;
}

static LRESULT CALLBACK RegionWndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    auto* state = reinterpret_cast<RegionOverlayState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));

    switch (uMsg) {
        case WM_CREATE: {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
            return 0;
        }

        case WM_SETCURSOR: {
            SetCursor(LoadCursorW(nullptr, IDC_CROSS));
            return TRUE;
        }

        case WM_KEYDOWN: {
            if (wParam == VK_ESCAPE && state) {
                state->accepted = false;
                state->done = true;
                DestroyWindow(hwnd);
            }
            return 0;
        }

        case WM_RBUTTONDOWN: {
            if (state) {
                state->accepted = false;
                state->done = true;
                DestroyWindow(hwnd);
            }
            return 0;
        }

        case WM_LBUTTONDOWN: {
            if (state) {
                state->dragging = true;
                state->startPt.x = static_cast<short>(LOWORD(lParam));
                state->startPt.y = static_cast<short>(HIWORD(lParam));
                state->currPt = state->startPt;
                SetCapture(hwnd);
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }

        case WM_MOUSEMOVE: {
            if (state && state->dragging) {
                state->currPt.x = static_cast<short>(LOWORD(lParam));
                state->currPt.y = static_cast<short>(HIWORD(lParam));
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }

        case WM_LBUTTONUP: {
            if (state && state->dragging) {
                state->dragging = false;
                ReleaseCapture();
                state->currPt.x = static_cast<short>(LOWORD(lParam));
                state->currPt.y = static_cast<short>(HIWORD(lParam));

                RECT sel = NormalizeRect(state->startPt, state->currPt);
                state->accepted = ((sel.right - sel.left) >= 4 && (sel.bottom - sel.top) >= 4);
                state->done = true;
                DestroyWindow(hwnd);
            }
            return 0;
        }

        case WM_ERASEBKGND: {
            return 1;
        }

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            if (state && state->hbmScreen) {
                HDC hdcBack = CreateCompatibleDC(hdc);
                HBITMAP hbmBack = CreateCompatibleBitmap(hdc, state->vw, state->vh);
                HGDIOBJ hOldBack = SelectObject(hdcBack, hbmBack);

                // 1. Draw frozen desktop
                HDC hdcSrc = CreateCompatibleDC(hdc);
                HGDIOBJ hOldSrc = SelectObject(hdcSrc, state->hbmScreen);
                BitBlt(hdcBack, 0, 0, state->vw, state->vh, hdcSrc, 0, 0, SRCCOPY);

                // 2. Apply semi-transparent dark tint across entire overlay
                if (state->hbmDim) {
                    HDC hdcDim = CreateCompatibleDC(hdc);
                    HGDIOBJ hOldDim = SelectObject(hdcDim, state->hbmDim);
                    BLENDFUNCTION bf = { AC_SRC_OVER, 0, 115, 0 };
                    AlphaBlend(hdcBack, 0, 0, state->vw, state->vh, hdcDim, 0, 0, 1, 1, bf);
                    SelectObject(hdcDim, hOldDim);
                    DeleteDC(hdcDim);
                }

                // 3. Reveal bright un-tinted selection + border + size label
                if (state->dragging) {
                    RECT sel = NormalizeRect(state->startPt, state->currPt);
                    int sw = sel.right - sel.left;
                    int sh = sel.bottom - sel.top;
                    if (sw > 0 && sh > 0) {
                        BitBlt(hdcBack, sel.left, sel.top, sw, sh, hdcSrc, sel.left, sel.top, SRCCOPY);

                        HPEN hPen = CreatePen(PS_SOLID, 2, RGB(24, 120, 240));
                        HGDIOBJ hOldPen = SelectObject(hdcBack, hPen);
                        HGDIOBJ hOldBrush = SelectObject(hdcBack, GetStockObject(NULL_BRUSH));
                        Rectangle(hdcBack, sel.left, sel.top, sel.right, sel.bottom);
                        SelectObject(hdcBack, hOldBrush);
                        SelectObject(hdcBack, hOldPen);
                        DeleteObject(hPen);

                        wchar_t sizeLabel[32] = {};
                        wsprintfW(sizeLabel, L"%d x %d", sw, sh);
                        int labelY = (sel.top >= 24) ? (sel.top - 22) : (sel.bottom + 4);
                        RECT textRc = { sel.left, labelY, sel.left + 140, labelY + 20 };
                        SetBkMode(hdcBack, OPAQUE);
                        SetBkColor(hdcBack, RGB(24, 120, 240));
                        SetTextColor(hdcBack, RGB(255, 255, 255));
                        DrawTextW(hdcBack, sizeLabel, -1, &textRc, DT_LEFT | DT_SINGLELINE | DT_NOCLIP);
                    }
                }

                SelectObject(hdcSrc, hOldSrc);
                DeleteDC(hdcSrc);

                BitBlt(hdc, 0, 0, state->vw, state->vh, hdcBack, 0, 0, SRCCOPY);
                SelectObject(hdcBack, hOldBack);
                DeleteObject(hbmBack);
                DeleteDC(hdcBack);
            }
            EndPaint(hwnd, &ps);
            return 0;
        }
    }

    return DefWindowProcW(hwnd, uMsg, wParam, lParam);
}

} // namespace

CaptureResult CaptureSelectedRegion(bool includeCursor) {
    CaptureResult result;

    RegionOverlayState state;
    state.vx = GetSystemMetrics(SM_XVIRTUALSCREEN);
    state.vy = GetSystemMetrics(SM_YVIRTUALSCREEN);
    state.vw = GetSystemMetrics(SM_CXVIRTUALSCREEN);
    state.vh = GetSystemMetrics(SM_CYVIRTUALSCREEN);
    if (state.vw <= 0 || state.vh <= 0) {
        return result;
    }

    HDC hdcScreen = GetDC(nullptr);
    if (!hdcScreen) {
        return result;
    }

    HDC hdcMem = CreateCompatibleDC(hdcScreen);
    state.hbmScreen = CreateCompatibleBitmap(hdcScreen, state.vw, state.vh);
    if (!hdcMem || !state.hbmScreen) {
        if (state.hbmScreen) DeleteObject(state.hbmScreen);
        if (hdcMem) DeleteDC(hdcMem);
        ReleaseDC(nullptr, hdcScreen);
        return result;
    }

    HGDIOBJ hOld = SelectObject(hdcMem, state.hbmScreen);
    BitBlt(hdcMem, 0, 0, state.vw, state.vh, hdcScreen, state.vx, state.vy, SRCCOPY | CAPTUREBLT);
    if (includeCursor) {
        RECT virtualRect = { state.vx, state.vy, state.vx + state.vw, state.vy + state.vh };
        OverlayMouseCursor(hdcMem, virtualRect);
    }
    SelectObject(hdcMem, hOld);

    // 1x1 black pixel for AlphaBlend dimming
    state.hbmDim = CreateCompatibleBitmap(hdcScreen, 1, 1);
    if (state.hbmDim) {
        HGDIOBJ hOldDim = SelectObject(hdcMem, state.hbmDim);
        PatBlt(hdcMem, 0, 0, 1, 1, BLACKNESS);
        SelectObject(hdcMem, hOldDim);
    }

    DeleteDC(hdcMem);
    ReleaseDC(nullptr, hdcScreen);

    constexpr wchar_t OVERLAY_CLASS[] = L"FocusSnapRegionOverlayClass";
    HINSTANCE hInst = GetModuleHandleW(nullptr);

    WNDCLASSEXW wc = { sizeof(wc) };
    wc.lpfnWndProc = RegionWndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(nullptr, IDC_CROSS);
    wc.lpszClassName = OVERLAY_CLASS;
    RegisterClassExW(&wc);

    HWND hwndOverlay = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
        OVERLAY_CLASS,
        L"",
        WS_POPUP | WS_VISIBLE,
        state.vx, state.vy, state.vw, state.vh,
        nullptr, nullptr, hInst, &state);

    if (hwndOverlay) {
        SetForegroundWindow(hwndOverlay);
        MSG msg;
        while (!state.done && GetMessageW(&msg, nullptr, 0, 0)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    UnregisterClassW(OVERLAY_CLASS, hInst);

    if (state.accepted) {
        RECT sel = NormalizeRect(state.startPt, state.currPt);
        int sw = sel.right - sel.left;
        int sh = sel.bottom - sel.top;

        HDC hdcScr = GetDC(nullptr);
        if (hdcScr) {
            HDC hdcSrc = CreateCompatibleDC(hdcScr);
            HDC hdcDst = CreateCompatibleDC(hdcScr);
            HBITMAP hbmCrop = CreateCompatibleBitmap(hdcScr, sw, sh);
            if (hdcSrc && hdcDst && hbmCrop) {
                HGDIOBJ oldSrc = SelectObject(hdcSrc, state.hbmScreen);
                HGDIOBJ oldDst = SelectObject(hdcDst, hbmCrop);
                if (BitBlt(hdcDst, 0, 0, sw, sh, hdcSrc, sel.left, sel.top, SRCCOPY)) {
                    result.hBitmap = hbmCrop;
                    result.rect = { state.vx + sel.left, state.vy + sel.top, state.vx + sel.right, state.vy + sel.bottom };
                    StrCopy(result.appName, _countof(result.appName), L"region");
                    result.success = true;
                } else {
                    DeleteObject(hbmCrop);
                }
                SelectObject(hdcSrc, oldSrc);
                SelectObject(hdcDst, oldDst);
            } else if (hbmCrop) {
                DeleteObject(hbmCrop);
            }
            if (hdcSrc) DeleteDC(hdcSrc);
            if (hdcDst) DeleteDC(hdcDst);
            ReleaseDC(nullptr, hdcScr);
        }
    }

    if (state.hbmDim) DeleteObject(state.hbmDim);
    if (state.hbmScreen) DeleteObject(state.hbmScreen);
    return result;
}

CaptureResult CaptureRegionRect(const RECT& regionRect, bool includeCursor) {
    CaptureResult result;

    int width = regionRect.right - regionRect.left;
    int height = regionRect.bottom - regionRect.top;
    if (width <= 0 || height <= 0) {
        return result;
    }

    HDC hdcScreen = GetDC(nullptr);
    if (!hdcScreen) {
        return result;
    }

    HDC hdcMem = CreateCompatibleDC(hdcScreen);
    if (!hdcMem) {
        ReleaseDC(nullptr, hdcScreen);
        return result;
    }

    HBITMAP hbm = CreateCompatibleBitmap(hdcScreen, width, height);
    if (!hbm) {
        DeleteDC(hdcMem);
        ReleaseDC(nullptr, hdcScreen);
        return result;
    }

    HGDIOBJ hOld = SelectObject(hdcMem, hbm);
    BOOL copied = BitBlt(hdcMem, 0, 0, width, height, hdcScreen, regionRect.left, regionRect.top, SRCCOPY | CAPTUREBLT);
    if (copied && includeCursor) {
        OverlayMouseCursor(hdcMem, regionRect);
    }
    SelectObject(hdcMem, hOld);

    DeleteDC(hdcMem);
    ReleaseDC(nullptr, hdcScreen);

    if (!copied) {
        DeleteObject(hbm);
        result.captureFailed = true;
        return result;
    }

    result.hBitmap = hbm;
    result.rect = regionRect;
    StrCopy(result.appName, _countof(result.appName), L"region");
    result.success = true;
    return result;
}

} // namespace FocusSnap
