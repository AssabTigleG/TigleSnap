# 05. FocusSnap Anatomy: Shell Tray Integration

Line-by-line engineering breakdown of [`src/tray.cpp`](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/src/tray.cpp).

---

## The System Tray Architecture

The Windows Taskbar Notification Area (commonly called the **System Tray**) is not managed by your process. It is an internal window owned and rendered by the Windows Explorer shell process (`explorer.exe`).

To display an icon in the tray, our application sends IPC (Inter-Process Communication) messages to Explorer using the Shell API function **`Shell_NotifyIconW`**:

```
FocusSnap.exe                                     explorer.exe (Shell Tray)
+-----------------------------+                   +--------------------------+
| NOTIFYICONDATAW nid;        |                   | Receives notification;   |
| nid.uCallbackMessage =      | ── IPC Call ────► | renders icon in taskbar  |
|     WM_TRAYICON;            |                   | corner.                  |
| Shell_NotifyIconW(NIM_ADD)  |                   +--------------------------+
+-----------------------------+                                │
               ▲                                               │ Mouse Right-Click
               │                                               ▼
               └────────── User Message Dispatched ────────────┘
                      (WM_TRAYICON, lParam: WM_RBUTTONUP)
```

---

## 1. Registering the Tray Icon (`NIM_ADD`)

```cpp
bool AddTrayIcon(HWND hwnd) {
    NOTIFYICONDATAW nid = { sizeof(nid) };
    nid.hWnd = hwnd;
    nid.uID = TRAY_ICON_UID;
    nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    nid.uCallbackMessage = WM_TRAYICON;
    nid.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wcscpy_s(nid.szTip, L"FocusSnap (Alt + 1)");

    return Shell_NotifyIconW(NIM_ADD, &nid) == TRUE;
}
```

- **`cbSize = sizeof(nid)`**: Win32 structure versioning convention. Allows Windows to determine which version of the API struct your program was compiled against.
- **`hWnd`**: The window that receives notification callbacks whenever the user moves or clicks the mouse over our tray icon.
- **`uCallbackMessage = WM_TRAYICON`**: A custom application message (`WM_APP + 1`) that Windows will send to our `WndProc`.
- **`szTip`**: The hover tooltip text.

---

## 2. Popup Menu & The `SetForegroundWindow` Rule

```cpp
void ShowTrayMenu(HWND hwnd) {
    POINT pt;
    GetCursorPos(&pt);

    // CRITICAL: Required by Windows so the menu dismisses when clicking elsewhere
    SetForegroundWindow(hwnd);

    HMENU hMenu = CreatePopupMenu();
    if (!hMenu) return;

    AppendMenuW(hMenu, MF_STRING, ID_TRAY_OPEN_FOLDER, L"Open Screenshots Folder");
    AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hMenu, MF_STRING, ID_TRAY_EXIT, L"Exit FocusSnap");

    TrackPopupMenu(hMenu, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN, pt.x, pt.y, 0, hwnd, nullptr);
    DestroyMenu(hMenu);
}
```

### The Classic Win32 Tray Bug
If you comment out `SetForegroundWindow(hwnd)`:
1. The popup menu will appear when you right-click the icon.
2. But if you click anywhere else on the screen to dismiss the menu, **the menu stays permanently stuck on the screen**.
3. Under Windows shell rules, `TrackPopupMenu` only dismisses automatically if the owner window is currently the active foreground window.
4. Calling `SetForegroundWindow(hwnd)` immediately before `TrackPopupMenu` resolves this behavior.

---

## 3. Launching Windows Explorer

When the user clicks **"Open Screenshots Folder"** (`ID_TRAY_OPEN_FOLDER`):

```cpp
std::wstring folder = FocusSnap::GetScreenshotsDirectory();
ShellExecuteW(nullptr, L"open", folder.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
```

- **`ShellExecuteW`**: Communicates with the Windows Shell to execute the default verb (`"open"`) associated with directories.
- Windows launches a new File Explorer window pre-navigated to `%USERPROFILE%\Desktop\Screenshots`.

---

## 4. Icon Deregistration (`NIM_DELETE`)

```cpp
void RemoveTrayIcon(HWND hwnd) {
    NOTIFYICONDATAW nid = { sizeof(nid) };
    nid.hWnd = hwnd;
    nid.uID = TRAY_ICON_UID;
    Shell_NotifyIconW(NIM_DELETE, &nid);
}
```

- Called inside `WM_DESTROY`.
- If an application terminates without calling `NIM_DELETE`, its icon becomes a **ghost icon** in the Windows taskbar that lingers until the user hovers their mouse over it.
