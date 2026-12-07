# 03. Window Graphics: DWM vs. GDI

Device contexts (`HDC`), bitmap memory buffers (`HBITMAP`), Bit Block Transfers (`BitBlt`), and DWM extended frame geometry.

---

## The Evolution of Windows Graphics

To understand how FocusSnap captures pixels, you must understand the two graphics architectures coexisting inside modern Windows:

1. **GDI (Graphics Device Interface)**:
   - Originates from Windows 1.0 (1985).
   - Draws 2D primitives (lines, text, bitmaps) using software rasterization on the CPU.
   - Applications draw directly into shared screen memory buffers.
2. **DWM (Desktop Window Manager)**:
   - Introduced in Windows Vista and expanded in Windows 10/11.
   - A GPU-accelerated Direct3D compositor.
   - Every application window renders off-screen into its own private DirectX surface; DWM composites all surfaces together with drop shadows, acrylic blur, and transparency before presenting to the display hardware.

---

## What is a Device Context (`HDC`)?

An `HDC` (Handle to a Device Context) is an GDI abstraction structure that pairs:
1. **A Surface (Canvas)**: Where pixels live (e.g. physical monitor, printer, or memory bitmap).
2. **A State Machine (Toolbox)**: Current drawing pen, brush, font, clipping region, and raster operation mode.

In FocusSnap, we operate on two distinct DCs in [`src/capture.cpp`](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/src/capture.cpp#L35-L42):
- **`GetDC(NULL)`**: Retrieves the Primary Display DC representing the entire virtual screen.
- **`CreateCompatibleDC(hdcScreen)`**: Creates an in-memory virtual DC living in RAM.

---

## Memory Buffers: `HBITMAP` & `BitBlt`

A newly created memory DC has a default canvas size of $1 \times 1$ monochrome pixel. To give it real memory, we must allocate a bitmap and bind it:

```
[ Primary Screen DC (GetDC(NULL)) ]
      │
      │  BitBlt(hdcMem, ..., hdcScreen, ..., SRCCOPY | CAPTUREBLT)
      ▼
[ Memory DC (CreateCompatibleDC) ]
      └── Bound to HBITMAP (CreateCompatibleBitmap)
```

1. **`CreateCompatibleBitmap(hdcScreen, width, height)`**: Allocates a physical memory buffer formatted to match the screen's color depth (typically 32-bit BGRA: 4 bytes per pixel).
2. **`SelectObject(hdcMem, hbm)`**: Replaces the $1 \times 1$ default canvas with our allocated bitmap buffer.
3. **`BitBlt` (Bit Block Transfer)**: Instructs the graphics engine to perform a block memory copy (similar to `memcpy` on pixel arrays) transferring pixel rows from screen memory to our bitmap buffer:
   - **`SRCCOPY`**: Direct copy overwrite.
   - **`CAPTUREBLT`**: Critical flag. Tells Windows to include layered, semi-transparent, and hardware-accelerated windows (e.g. Chrome, Discord, modern Windows UI) that would otherwise appear as black rectangles.

---

## The Invisible Border Problem: `GetWindowRect` vs. `DWM`

On Windows 10 and 11, windows appear to have thin or zero borders. However, for mouse accessibility, Windows adds an **invisible 7-pixel resize border** around every window.

```
Standard GetWindowRect Bounds:
┌──────────────────────────────────────────────┐
│ [Invisible 7px Border - Captures Desktop]    │
│    ┌────────────────────────────────────┐    │
│    │ Visible Window Content             │    │
│    │                                    │    │
│    └────────────────────────────────────┘    │
│                                              │
└──────────────────────────────────────────────┘
```

- If you call `GetWindowRect(hwnd, &rect)`, it returns the outer box including the invisible margins. A screenshot taken with those coordinates captures a frame of whatever wallpaper or background apps were behind the window.
- **The DWM Solution** in [`src/capture.cpp`](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/src/capture.cpp#L21):
  ```cpp
  DwmGetWindowAttribute(hwnd, DWMWA_EXTENDED_FRAME_BOUNDS, &rect, sizeof(rect));
  ```
  This queries the Desktop Window Manager directly for the true visual geometry rendered on screen by the GPU, cropping away all invisible border margins cleanly.
