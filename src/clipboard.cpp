#include "clipboard.hpp"

namespace FocusSnap {

bool CopyBitmapToClipboard(HWND hwndOwner, HBITMAP hBitmap) {
    if (!hBitmap) {
        return false;
    }

    // Duplicate bitmap because SetClipboardData transfers ownership to the system
    HBITMAP hbmCopy = static_cast<HBITMAP>(CopyImage(hBitmap, IMAGE_BITMAP, 0, 0, LR_COPYRETURNORG));
    if (!hbmCopy) {
        return false;
    }

    bool opened = false;
    for (int attempt = 0; attempt < 3; ++attempt) {
        if (OpenClipboard(hwndOwner)) {
            opened = true;
            break;
        }
        if (attempt < 2) {
            Sleep(10);
        }
    }

    if (!opened) {
        DeleteObject(hbmCopy);
        return false;
    }

    EmptyClipboard();
    HANDLE hData = SetClipboardData(CF_BITMAP, hbmCopy);
    CloseClipboard();

    if (!hData) {
        DeleteObject(hbmCopy);
        return false;
    }

    return true;
}

} // namespace FocusSnap
