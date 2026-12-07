# 04. Subsystems, DPI Scaling, & Working Set Memory

The Windows PE subsystem flag, per-monitor DPI coordinate virtualization, and working set memory trimming.

---

## The Subsystem Flag: Why No Console Window Appears

Every Windows executable contains a **Portable Executable (PE) Header** that instructs the OS loader how to initialize the process.

Within the PE Optional Header sits the **Subsystem Field**:

| Subsystem | Entrypoint Symbol | Behavior |
| :--- | :--- | :--- |
| **`IMAGE_SUBSYSTEM_WINDOWS_CUI` (Console)** | `main` or `wmain` | The Windows kernel spawns a `conhost.exe` console window and attaches standard I/O streams (`stdin`, `stdout`, `stderr`). |
| **`IMAGE_SUBSYSTEM_WINDOWS_GUI` (Windows)** | `WinMain` or `wWinMain` | The OS initializes the process silently without attaching any console window. |

In [`build.bat`](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/build.bat#L26), the linker flag `/SUBSYSTEM:WINDOWS` stamps the PE header with the GUI subsystem value. As a result, FocusSnap runs completely headless in the background without flashing a black command prompt window on launch.

---

## Per-Monitor DPI Scaling & Coordinate Virtualization

Modern displays often run at high resolutions (e.g., $4\text{K}$ at $150\%$ or $200\%$ scaling).

### The DPI Unaware Trap
If a program does not declare DPI awareness, Windows treats it as a legacy $96\text{ DPI}$ ($100\%$) application. If the monitor is scaled at $150\%$:
1. Windows reports fake, downscaled coordinates to the application.
2. When the app draws or queries bounds, Windows takes the rendered output and stretches it using bilinear filtering.
3. If FocusSnap were DPI-unaware, calling `GetWindowRect` or `DwmGetWindowAttribute` would return virtualized coordinates. The resulting `BitBlt` would capture the wrong region of the physical display and produce a blurry, offset image.

### Per-Monitor V2 Awareness
In [`src/main.cpp`](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/src/main.cpp#L75):
```cpp
SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
```
- Must be called before creating any windows or querying display coordinates.
- Instructs the DWM and GDI subsystems that FocusSnap understands physical raw display pixels across multiple monitors with different scaling factors ($100\%$, $150\%$, $200\%$).
- Coordinates returned by `DwmGetWindowAttribute` map 1:1 to physical screen pixels.

---

## Working Set Memory Management

In Windows Task Manager, "Memory" represents the **Working Set**: the collection of virtual memory pages currently mapped into physical RAM chips.

### Private vs. Shared Working Set
- **Shared Working Set**: Memory pages shared among multiple processes (e.g. read-only code sections of `kernel32.dll`, `user32.dll`, `gdiplus.dll`).
- **Private Working Set**: Memory uniquely allocated and modified by your process (heap buffers, stack frames).

### Trimming the Working Set
When FocusSnap starts, Windows loads system DLLs, builds internal symbol tables, and initializes GDI+, temporarily consuming $\sim 17\text{ MB}$ of memory pages.

In [`src/main.cpp`](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/src/main.cpp#L137):
```cpp
SetProcessWorkingSetSize(GetCurrentProcess(), static_cast<SIZE_T>(-1), static_cast<SIZE_T>(-1));
```
- Passing `(SIZE_T)-1` to both parameters is an explicit kernel signal telling the Windows Memory Manager: *"I have finished initialization. Inspect my process working set and reclaim all pages that are not actively being referenced."*
- Unreferenced pages are shed, dropping private working memory down to $\sim 4.3\text{ MB}$.
- We call this immediately after initialization and right after each screenshot capture so FocusSnap never hoards system RAM while sitting idle in the tray.
