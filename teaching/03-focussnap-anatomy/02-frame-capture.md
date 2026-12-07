# 02. FocusSnap Anatomy: Pixel Extraction Engine

Line-by-line engineering breakdown of [`src/capture.cpp`](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/src/capture.cpp).

---

## 1. Foreground Window Filtering

```cpp
HWND hwnd = GetForegroundWindow();
if (!hwnd || !IsWindow(hwnd)) return result;

// Skip minimized windows or the desktop itself
if (IsIconic(hwnd) || hwnd == GetDesktopWindow() || hwnd == GetShellWindow()) {
    return result;
}
```

- **`GetForegroundWindow()`**: Queries the kernel for the top-level window handle currently bound to user keyboard input.
- **`IsIconic(hwnd)`**: Returns `TRUE` if the window is currently minimized to the taskbar. A minimized window has zero physical screen dimensions; attempting to capture it produces an invalid $0 \times 0$ bitmap.
- **Desktop / Shell Filter**: If the user presses `Alt + 1` while clicking on the empty desktop wallpaper, `GetForegroundWindow` returns the desktop window or Windows Explorer shell worker. Capturing the entire 4K desktop wallpaper would defeat the purpose of "focused window" capture, so FocusSnap ignores it.

---

## 2. Geometry Calculation via DWM

```cpp
RECT rect = {0};
HRESULT hr = DwmGetWindowAttribute(hwnd, DWMWA_EXTENDED_FRAME_BOUNDS, &rect, sizeof(rect));
if (FAILED(hr)) {
    if (!GetWindowRect(hwnd, &rect)) return result;
}

int width = rect.right - rect.left;
int height = rect.bottom - rect.top;
if (width <= 0 || height <= 0) return result;
```

- **`DwmGetWindowAttribute`**: Interrogates the Desktop Window Manager compositor process (`dwm.exe`).
- **`DWMWA_EXTENDED_FRAME_BOUNDS`**: Requests the bounding rectangle in screen coordinates that reflects the true visual representation of the window, stripping away the invisible 7-pixel click margin.
- **Fallback**: If running on an older OS or in a virtualized environment where DWM hardware composition is disabled, the code gracefully falls back to legacy `GetWindowRect`.

---

## 3. The Rasterization Pipeline

```cpp
HDC hdcScreen = GetDC(NULL);
HDC hdcMem = CreateCompatibleDC(hdcScreen);
HBITMAP hbm = CreateCompatibleBitmap(hdcScreen, width, height);
HGDIOBJ hOld = SelectObject(hdcMem, hbm);
```

1. **`GetDC(NULL)`**: Requests the GDI display device context for the primary display screen.
2. **`CreateCompatibleDC(hdcScreen)`**: Allocates an in-memory graphics context with identical color depth (32-bit True Color) and pixel properties as the physical monitor.
3. **`CreateCompatibleBitmap(hdcScreen, width, height)`**: Allocates a physical bitmap buffer in memory of exactly `width * height * 4` bytes.
4. **`SelectObject(hdcMem, hbm)`**: Binds the allocated bitmap to the memory DC. It returns `hOld`, which is a handle to the default $1 \times 1$ placeholder bitmap. Storing `hOld` is mandatory so it can be restored before releasing the DC.

---

## 4. Hardware BitBlt & Resource Cleanup

```cpp
BOOL bitBltSuccess = BitBlt(hdcMem, 0, 0, width, height, hdcScreen, rect.left, rect.top, SRCCOPY | CAPTUREBLT);

SelectObject(hdcMem, hOld);
DeleteDC(hdcMem);
ReleaseDC(NULL, hdcScreen);

if (!bitBltSuccess) {
    DeleteObject(hbm);
    return result;
}
```

- **`BitBlt` Execution**: The graphics driver copies pixel data from `hdcScreen` at coordinate `(rect.left, rect.top)` into `hdcMem` at `(0, 0)`.
- **`CAPTUREBLT`**: Captures layered windows, translucent glass elements, and GPU-composited surfaces.
- **The Golden Rule of GDI Cleanup**:
  - `SelectObject(hdcMem, hOld)`: You cannot delete a bitmap while it is currently selected into a device context. Restoring `hOld` unbinds `hbm`.
  - `DeleteDC(hdcMem)`: Frees the memory DC structure.
  - `ReleaseDC(NULL, hdcScreen)`: Releases the shared screen device context back to Windows.
