# TigleSnap

Ultra-lightweight, zero-CRT native Win32/C++20 screenshot utility for Windows.

## Features

- **Focused Window Capture (`Alt + 1`)**: Captures the active foreground window using `DWMWA_EXTENDED_FRAME_BOUNDS` (cropped cleanly to monitor bounds) with automatic `PrintWindow` fallback when occluded.
- **Drag-to-Select Region (`Alt + 2`)**: Freezes the virtual desktop with a dimmed `AlphaBlend` overlay, crosshair cursor, and live `W x H` dimension badge.
- **Repeat Last Area (`Alt + 3`)**: Re-captures the last selected screen region without re-dragging.
- **Dual Output**: Copies to the Windows Clipboard (`CF_BITMAP` with lock retry) and optionally saves PNG/JPEG files with sanitized process-name prefixes (e.g. `code_20261207_103000.png`).
- **System Tray Controls**: Toggle *Save Screenshots to Disk*, *Client Area Only*, *Include Cursor*, *Prefix App Name*, *Play Sound*, *Pause Hotkey*, and *Start with Windows* directly from the tray menu (persisted to `TigleSnap.ini`).
- **Minimal Footprint**: ~30 KB standalone executable, zero CRT DLL dependencies (`/NODEFAULTLIB`), on-demand `gdiplus.dll` loading, and 0% idle CPU.

## Configuration (`TigleSnap.ini`)

Optional INI file placed next to `TigleSnap.exe`:

```ini
[TigleSnap]
Hotkey=Alt+1
AreaHotkey=Alt+2
RepeatHotkey=Alt+3
SaveFolder=
Format=png
SaveToFile=1
ClientOnly=0
IncludeCursor=0
PrefixAppName=1
Sound=1
VisualFeedback=flash
```

## Build

```cmd
build.bat
```

Output: `bin\TigleSnap.exe`
