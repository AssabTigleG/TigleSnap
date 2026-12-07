# 01. FocusSnap Anatomy: Entrypoint & Lifecycle

Line-by-line engineering breakdown of [`src/main.cpp`](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/src/main.cpp).

---

## The Signature of `wWinMain`

```cpp
int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int)
```

1. **`WINAPI`**: A macro expanding to `__stdcall`. Instructs the compiler to use standard x86/x64 calling conventions where the callee cleans arguments from the stack.
2. **`HINSTANCE hInstance`**: A handle representing the base memory address where Windows mapped the executable's image into the process virtual address space (typically `0x00400000` or randomized by ASLR).
3. **`PWSTR`**: Wide-character string containing command-line arguments (equivalent to `wchar_t*`).

---

## 1. Single-Instance Enforcement via Named Mutex

```cpp
HANDLE hMutex = CreateMutexW(nullptr, TRUE, L"Local\\FocusSnap_SingleInstance_Mutex");
if (GetLastError() == ERROR_ALREADY_EXISTS) {
    MessageBoxW(nullptr, L"FocusSnap is already running in the system tray...", ...);
    if (hMutex) CloseHandle(hMutex);
    return 0;
}
```

- **What is a Mutex (Mutual Exclusion)?**: A kernel object designed for thread and inter-process synchronization.
- **The `Local\` Namespace**: Tells Windows the mutex name is visible to all processes within the current user's login session.
- **`ERROR_ALREADY_EXISTS`**: If FocusSnap is already running in the background, `CreateMutexW` returns a valid handle but sets this last error code. The second instance shows an alert dialog and immediately exits without creating duplicate tray icons or crashing hotkey registrations.

---

## 2. Hidden Window Creation

A background application without a visible UI still needs a window handle (`HWND`) to receive Windows messages (hotkeys, tray mouse clicks, timer ticks):

```cpp
WNDCLASSEXW wc = { sizeof(wc) };
wc.lpfnWndProc = WndProc;
wc.hInstance = hInstance;
wc.lpszClassName = CLASS_NAME;
RegisterClassExW(&wc);

HWND hwnd = CreateWindowExW(0, CLASS_NAME, L"FocusSnap", WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, hInstance, nullptr);
```

- **`WS_POPUP`**: Creates a window with no borders, no title bar, and zero initial width/height.
- **Why not `HWND_MESSAGE`?**: While Windows supports pure "message-only" windows via `HWND_MESSAGE`, the Windows Shell Tray implementation on some OS builds fails to route taskbar notification callbacks to message-only windows. A hidden top-level `WS_POPUP` window is universally compatible with the system tray.

---

## 3. Hotkey Registration & `MOD_NOREPEAT`

```cpp
UINT fsModifiers = MOD_ALT;
#if defined(MOD_NOREPEAT)
fsModifiers |= MOD_NOREPEAT;
#endif

BOOL hotkeyRegistered = RegisterHotKey(hwnd, HOTKEY_ID, fsModifiers, '1');
```

- **`RegisterHotKey`**: Tells the Windows input subsystem to intercept `Alt + 1` system-wide, regardless of which third-party application currently holds keyboard focus.
- **`MOD_NOREPEAT`**: Crucial performance flag. Without this, holding down the hotkey for 1 second generates dozens of repeated events per second, causing a storm of screen captures that consumes disk space and freezes I/O.

---

## 4. Hotkey Dispatch Inside `WndProc`

```cpp
case WM_HOTKEY: {
    if (wParam == HOTKEY_ID) {
        FocusSnap::CaptureResult cap = FocusSnap::CaptureFocusedWindow();
        if (cap.success && cap.hBitmap) {
            FocusSnap::CopyBitmapToClipboard(hwnd, cap.hBitmap);
            std::wstring savePath = FocusSnap::GenerateScreenshotFilePath();
            FocusSnap::SaveBitmapToPng(cap.hBitmap, savePath);
            MessageBeep(MB_OK); // Fast, non-blocking auditory feedback
            DeleteObject(cap.hBitmap); // Free bitmap memory immediately
            SetProcessWorkingSetSize(GetCurrentProcess(), static_cast<SIZE_T>(-1), static_cast<SIZE_T>(-1));
        }
    }
    return 0;
}
```

- When `WM_HOTKEY` arrives, FocusSnap executes the capture pipeline sequentially:
  1. Capture screen area -> generates `HBITMAP`.
  2. Duplicate bitmap to system clipboard.
  3. Encode bitmap to PNG file on disk.
  4. Emit confirmation sound (`MessageBeep(MB_OK)`).
  5. Delete source `HBITMAP`.
  6. Trim process working set memory.
