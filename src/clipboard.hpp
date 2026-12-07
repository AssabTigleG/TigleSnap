#pragma once
#include <windows.h>

namespace FocusSnap {

// Copies an HBITMAP to the Windows clipboard as CF_BITMAP.
// Duplicates the handle so the caller retains ownership of hBitmap.
bool CopyBitmapToClipboard(HWND hwndOwner, HBITMAP hBitmap);

} // namespace FocusSnap
