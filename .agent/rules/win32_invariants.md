# TigleSnap Win32 & Zero-CRT Invariants

1. **Zero-CRT Compilation**: Compile with `/O1 /Oi /GS- /GR- /GL /Gy /NODEFAULTLIB /ENTRY:wWinMainCRTStartup` (`src/crt_stubs.cpp` compiled without `/GL`) and link only OS DLLs (`kernel32`, `user32`, `gdi32`, `dwmapi`, `shell32`, `ole32`, `advapi32`, `msimg32`).
2. **On-Demand GDI+**: Load `gdiplus.dll` via `LoadLibraryW`, invoke flat C exports, call `GdiplusShutdown`, and `FreeLibrary` inside `SaveBitmapToFile`.
3. **Capture Accuracy**: Filter `Shell_TrayWnd`, `Progman`, `WorkerW`, desktop, and shell windows; clamp bounds to `MONITORINFO::rcMonitor`; crop `PrintWindow` via `GetWindowRect` delta when occluded by uncloaked windows.
4. **Resource & Idle Budget**: Keep the main loop blocking on `GetMessageW` (0% idle CPU), trim working set after captures (`SetProcessWorkingSetSize(-1, -1)`), and keep binary imports free of CRT DLLs.
5. **Config Persistence**: Persist tray boolean toggles to `TigleSnap.ini` via `SaveConfigBool` (`WritePrivateProfileStringW`) and update the tray tooltip via `UpdateTrayTooltip`.
