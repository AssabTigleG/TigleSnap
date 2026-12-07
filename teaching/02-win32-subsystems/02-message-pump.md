# 02. The Message Pump & Event Loop

Thread message queues, kernel thread blocking, window procedures (`WndProc`), and the mechanics of 0.0% idle CPU consumption.

---

## The Thread Message Queue Architecture

Windows is fundamentally an event-driven operating system. Whenever a physical hardware interrupt occurs (keyboard pressed, mouse moved) or a system event fires (hotkey triggered, window resized), the kernel routes a `MSG` structure into the target thread's **Thread Message Queue**.

```
Hardware / OS Event (e.g. User presses Alt + 1)
                     │
                     ▼
       Windows Kernel (win32k.sys)
                     │
                     ▼
  Thread Message Queue for FocusSnap.exe
  [ MSG: WM_HOTKEY, wParam: 101, lParam: ... ]
                     │
                     ▼
          GetMessageW(&msg, ...)
                     │
                     ▼
       DispatchMessageW(&msg) ────────► WndProc(hwnd, WM_HOTKEY, ...)
```

---

## The Win32 Message Structure

In `<winuser.h>`, every event is packaged into this exact memory struct:

```cpp
typedef struct tagMSG {
    HWND   hwnd;     // Target window handle
    UINT   message;  // Message identifier (e.g., WM_HOTKEY = 0x0312)
    WPARAM wParam;   // First 64-bit parameter (identifier / code)
    LPARAM lParam;   // Second 64-bit parameter (coordinates / pointers)
    DWORD  time;     // Time message was posted
    POINT  pt;       // Cursor position on screen
} MSG;
```

---

## Why FocusSnap Consumes 0.0% Idle CPU

Look at the message pump in [`src/main.cpp`](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/src/main.cpp#L139-L142):

```cpp
MSG msg;
while (GetMessageW(&msg, nullptr, 0, 0)) {
    TranslateMessage(&msg);
    DispatchMessageW(&msg);
}
```

### The Kernel Blocking Mechanism
1. `GetMessageW` makes a system call to the Windows kernel asking: *"Are there any messages in this thread's queue?"*
2. **If the queue is empty**: The kernel removes FocusSnap from the CPU's list of active threads and transitions its state from `RUNNING` to `WAITING` (Blocked).
3. While in the `WAITING` state, the CPU scheduler **never allocates a single time slice or cycle** to the process. The process uses physically zero CPU instructions.
4. When you press `Alt + 1`, the keyboard hardware interrupt occurs. The kernel posts `WM_HOTKEY` to our queue and wakes the thread, moving it back to `READY`.
5. `GetMessageW` returns `TRUE`, populating the `msg` struct.

---

## `TranslateMessage` and `DispatchMessageW`

1. **`TranslateMessage(&msg)`**: Translates raw virtual keyboard messages (`WM_KEYDOWN`, `WM_KEYUP`) into character messages (`WM_CHAR`) based on the active keyboard layout. For hotkeys, it is a no-op.
2. **`DispatchMessageW(&msg)`**:
   - The OS inspects `msg.hwnd`.
   - It queries the internal Window Class registry to find the function pointer registered during initialization (`wc.lpfnWndProc = WndProc`).
   - The OS calls that function pointer directly, passing:
     ```cpp
     WndProc(msg.hwnd, msg.message, msg.wParam, msg.lParam);
     ```

---

## Clean Shutdown: `PostQuitMessage`

Notice how FocusSnap exits in [`src/main.cpp`](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/src/main.cpp#L61-L66):

```cpp
case WM_DESTROY: {
    FocusSnap::RemoveTrayIcon(hwnd);
    UnregisterHotKey(hwnd, HOTKEY_ID);
    PostQuitMessage(0);
    return 0;
}
```

- `PostQuitMessage(0)` places a special `WM_QUIT` message into the thread message queue.
- When `GetMessageW` retrieves `WM_QUIT`, language rules dictate it returns `FALSE` (0).
- The `while` loop terminates, executing the cleanup instructions following the loop and exiting `wWinMain`.
