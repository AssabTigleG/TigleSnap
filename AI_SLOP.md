1. Never include C++ STL headers (`<string>`, `<vector>`, `<filesystem>`) or enable `/EHsc` or `/GR` in FocusSnap source files.
2. Never link against CRT libraries (`libcmt`, `msvcrt`) or `delayimp.lib` when `/NODEFAULTLIB` is configured.
3. Never call `GdiplusStartup` at application startup; load and unload `gdiplus.dll` strictly inside `SaveBitmapToFile`.
4. Never pass `std::wstring` across module boundaries; use fixed `wchar_t` buffers and `strutil.hpp` helpers.
5. Never call `TrackPopupMenu` without a preceding `SetForegroundWindow(hwnd)` and a trailing `PostMessageW(hwnd, WM_NULL, 0, 0)`.
6. Never use ad-hoc shell scripts (`sed`, `python -c`, PowerShell `-replace`) to modify source files; use `edit_file` or `write_file`.
7. Never duplicate cursor-overlay or post-capture clipboard/save/feedback pipelines across window and region capture handlers; reuse `OverlayMouseCursor` and `ProcessCaptureResult`.
