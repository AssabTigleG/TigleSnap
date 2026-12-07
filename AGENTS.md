# AGENTS.md — FocusSnap

Ultra-lightweight native Win32/C++20 background screenshot utility (`bin/FocusSnap.exe`, ~30 KB, zero CRT DLL dependencies, 0% idle CPU).

---

## Mandatory Engineering Invariants

1. **Zero-CRT & Minimal Footprint**: Never introduce C++ STL (`<string>`, `<vector>`, `<filesystem>`), `/EHsc`, `/GR`, or CRT runtime DLLs; use `strutil.hpp`, `crt_stubs.cpp`, and Win32 APIs (`HeapAlloc`, `wsprintfW`, `CreateDirectoryW`).
2. **Verify Every Change**: Every code edit must compile cleanly with zero warnings via `.\build.bat` and pass `dumpbin /imports` verification (OS DLLs only, zero CRT DLLs).
3. **Preserve User Governance**: Read `.agent/learning.md` and `.agent/rules/` before modifying capture, storage, tray, or build files.

---

## Critical Commands

| Task | Command |
| :--- | :--- |
| **Build Release (`FocusSnap.exe`)** | `.\build.bat` |
| **CMake Build** | `cmake -B build && cmake --build build --config Release` |
| **Check Binary Size** | `Get-Item bin\FocusSnap.exe \| Select-Object Name, Length` |
| **Verify Zero-CRT Imports** | `dumpbin /imports bin\FocusSnap.exe \| findstr /i .dll` |

---

## Architectural Rules Index

| Rule File | Scope |
| :--- | :--- |
| [`.agent/rules/code_intelligence.md`](file:///c:/Users/AssabTigle/Documents/GitHub/C++%20Projects/FocusSnap/.agent/rules/code_intelligence.md) | File editing tools, AST-first refactors, non-redundant reading |
| [`.agent/rules/concise_communication.md`](file:///c:/Users/AssabTigle/Documents/GitHub/C++%20Projects/FocusSnap/.agent/rules/concise_communication.md) | Ultra-concise responses, clickable `file:///` links, zero fluff |
| [`.agent/rules/win32_invariants.md`](file:///c:/Users/AssabTigle/Documents/GitHub/C++%20Projects/FocusSnap/.agent/rules/win32_invariants.md) | Zero-CRT `/NODEFAULTLIB`, flat GDI+, DWM bounds, tray & clipboard contracts |
| [`.agent/learning.md`](file:///c:/Users/AssabTigle/Documents/GitHub/C++%20Projects/FocusSnap/.agent/learning.md) | Chronological engineering lessons |
| [`AI_SLOP.md`](file:///c:/Users/AssabTigle/Documents/GitHub/C++%20Projects/FocusSnap/AI_SLOP.md) | Prohibited code and build anti-patterns |

---

## Module Architecture

- `src/main.cpp` — `wWinMainCRTStartup`, single-instance mutex, `WM_HOTKEY` / `WM_TRAYICON` / `WM_COMMAND` dispatch.
- `src/capture.cpp` — Foreground window capture (`DWMWA_EXTENDED_FRAME_BOUNDS`, `ClientOnly`, `PrintWindow` occlusion fallback, `IncludeCursor`).
- `src/region.cpp` — Frozen virtual-desktop `AlphaBlend` crosshair overlay for `Alt + 2` / *Select Area...* capture.
- `src/clipboard.cpp` — `CF_BITMAP` publisher with 3-attempt `OpenClipboard` lock retry.
- `src/storage.cpp` — On-demand `LoadLibraryW(L"gdiplus.dll")` flat GDI+ PNG/JPEG encoder.
- `src/config.cpp` — Optional `FocusSnap.ini` reader/writer (`GetPrivateProfile*` / `WritePrivateProfileStringW`).
- `src/tray.cpp` — `Shell_NotifyIconW`, `TrackPopupMenu`, and `HKCU\...\Run` startup management.
- `src/strutil.hpp` & `src/crt_stubs.cpp` — Inline Win32 string helpers and non-`/GL` `memset`/`memcpy` stubs.
