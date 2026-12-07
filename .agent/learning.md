# Learnings

Engineering conventions distilled from FocusSnap development and verification. Points are strictly chronological, single-sentence imperatives without categorical subheadings.

## 2026-12-06

1. Compile `src/crt_stubs.cpp` without `/GL` and declare `memset`/`memcpy` before `#pragma function(...)` to prevent MSVC `error C2268` and `error C2169` under `/NODEFAULTLIB`.
2. Compile with `/GR-` and avoid C++ STL headers (`<filesystem>`, `<vector>`, `<string>`) and `/EHsc` so `type_info::`vftable`` and CRT exception machinery are never referenced under `/NODEFAULTLIB`.
3. Load `gdiplus.dll` dynamically via `LoadLibraryW` and flat GDI+ C APIs (`GdipCreateBitmapFromHBITMAP`, `GdipSaveImageToFile`, `GdipDisposeImage`) instead of `/DELAYLOAD:gdiplus.dll` (`delayimp.lib`), which pulls in CRT `_load_config_used` symbols.
4. Always clamp `DWMWA_EXTENDED_FRAME_BOUNDS` against `MonitorFromWindow` (`MONITORINFO::rcMonitor`) via `IntersectRect` to prevent off-screen padding on maximized or edge-snapped windows.
5. When falling back to `PrintWindow(hwnd, ..., PW_RENDERFULLCONTENT)` for occluded windows, render `GetWindowRect` dimensions into a temporary DC and `BitBlt` from `(targetRect.left - winRect.left, targetRect.top - winRect.top)` so DWM invisible borders are cropped cleanly.
6. Skip `DWMWA_CLOAKED` and invisible windows during Z-order occlusion checks so hidden UWP or virtual-desktop windows do not falsely trigger `PrintWindow`.
7. Retry `OpenClipboard` up to 3 times with `Sleep(10)` between attempts to avoid silent clipboard copy failures when clipboard managers hold a transient lock.
8. Always call `PostMessageW(hwnd, WM_NULL, 0, 0)` immediately after `TrackPopupMenu` so the system tray popup menu dismisses reliably on outside clicks.
9. Track first-run auto-start in `HKCU\Software\FocusSnap\StartupConfigured` (`REG_DWORD`) before writing `HKCU\Software\Microsoft\Windows\CurrentVersion\Run\FocusSnap` so user unchecks are respected on subsequent launches.

## 2026-12-07

10. Composite the mouse cursor onto the frozen virtual-desktop snapshot inside `CaptureSelectedRegion` before displaying the `IDC_CROSS` overlay so `IncludeCursor` captures the original pointer rather than the selection crosshair.
11. Route all capture modes (`CaptureFocusedWindow`, `CaptureSelectedRegion`, `CaptureRegionRect`) through shared `OverlayMouseCursor` and `ProcessCaptureResult` helpers so cursor rendering, clipboard copy, disk save, feedback, and `SetProcessWorkingSetSize` trimming stay uniform.
