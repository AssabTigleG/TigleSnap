# 01. Handles & Kernel Objects

The mechanics of opaque operating system tokens, user-mode vs. kernel-mode memory isolation, and handle management.

---

## User-Mode vs. Kernel-Mode Isolation

Modern x86-64 CPUs enforce hardware security rings:
- **Ring 0 (Kernel Mode)**: The OS kernel (`ntoskrnl.exe`, `win32k.sys`) and hardware device drivers have unrestricted access to physical memory, CPU control registers, and I/O ports.
- **Ring 3 (User Mode)**: User applications (like FocusSnap) run in isolated virtual address spaces. They cannot directly touch physical hardware or modify other processes' memory.

When an application asks Windows to open a file, create a mutex, or draw to a window, the CPU switches execution context from Ring 3 to Ring 0 via the `syscall` CPU instruction.

---

## What is a `HANDLE`?

Windows never hands user-mode applications direct pointers to internal kernel memory structures. Doing so would allow a buggy or malicious application to corrupt kernel state.

Instead, the OS hands the program an **opaque token** called a `HANDLE`:
- Conceptually, a `HANDLE` is an integer index (an offset) into a private **Process Handle Table** maintained inside kernel memory.
- When you pass a `HANDLE` back to a Win32 function, the kernel looks up the index in your process table, verifies permissions, and locates the real underlying kernel object.

```
User Mode (FocusSnap Process)             Kernel Mode (ntoskrnl.exe)
+---------------------------+              +------------------------------+
| HANDLE hMutex = 0x00000084| ──────────►  | Process Handle Table         |
+---------------------------+              | [Index 0x84] ──► Real Mutex  |
                                           |                  Kernel Data |
                                           +------------------------------+
```

---

## The Three Families of Windows Handles

Not all handles in Windows are the same. They belong to three distinct subsystems with different lifecycles and cleanup APIs:

### 1. Kernel Handles (`HANDLE`)
- **Objects**: Mutexes, Events, Threads, Processes, Files.
- **Scope**: Managed by the Windows Object Manager. Reference-counted by the kernel.
- **Lifetime**: Persist until the reference count drops to zero.
- **Release API**: `CloseHandle(h)`
- **In FocusSnap**: [`src/main.cpp`](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/src/main.cpp#L78):
  ```cpp
  HANDLE hMutex = CreateMutexW(nullptr, TRUE, L"Local\\FocusSnap_SingleInstance_Mutex");
  // ...
  CloseHandle(hMutex);
  ```

### 2. User Handles (`HWND`, `HMENU`, `HICON`)
- **Objects**: Windows (`HWND`), Menus (`HMENU`), Notification Icons (`HICON`).
- **Scope**: Managed by `win32k.sys` (Windows User subsystem).
- **Lifetime**: Tied to the desktop window tree.
- **Release API**: `DestroyWindow(hwnd)`, `DestroyMenu(hmenu)`, `DestroyIcon(hicon)`.
- **In FocusSnap**: [`src/main.cpp`](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/src/main.cpp#L106):
  ```cpp
  HWND hwnd = CreateWindowExW(0, CLASS_NAME, L"FocusSnap", WS_POPUP, ...);
  ```

### 3. GDI Handles (`HDC`, `HBITMAP`, `HBRUSH`, `HPEN`)
- **Objects**: Graphics Device Interface objects used for raster drawing and bitmap buffers.
- **Scope**: Managed by GDI graphics engine.
- **Limit**: Windows enforces a hard limit of 10,000 GDI handles per process. Leaking GDI handles quickly corrupts the system UI.
- **Release API**: `DeleteObject(hbm)`, `DeleteDC(hdcMem)`, `ReleaseDC(hwnd, hdc)`.
- **In FocusSnap**: [`src/capture.cpp`](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/src/capture.cpp#L48):
  ```cpp
  HBITMAP hbm = CreateCompatibleBitmap(hdcScreen, width, height);
  // ...
  DeleteObject(hbm);
  ```
