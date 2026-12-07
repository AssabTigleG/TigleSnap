# 03. FocusSnap Anatomy: Clipboard Protocols

Line-by-line engineering breakdown of [`src/clipboard.cpp`](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/src/clipboard.cpp).

---

## The System-Wide Clipboard Architecture

The Windows Clipboard is a shared memory mechanism accessible by every application running in the user session. Because it is a shared resource, concurrent access is guarded by a system-wide mutual exclusion lock:

```
FocusSnap Process                      Windows Subsystem
+-------------------------+            +----------------------------+
| 1. OpenClipboard(hwnd)  | ─────────► | Locks clipboard lock       |
| 2. EmptyClipboard()     | ─────────► | Clears previous formats    |
| 3. SetClipboardData(...) | ─────────► | OS assumes handle ownership|
| 4. CloseClipboard()     | ─────────► | Unlocks clipboard lock     |
+-------------------------+            +----------------------------+
```

---

## 1. The Ownership Transfer Trap

Look at lines 10–14 of [`src/clipboard.cpp`](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/src/clipboard.cpp#L10-L14):

```cpp
// Duplicate bitmap because SetClipboardData transfers ownership to the system
HBITMAP hbmCopy = static_cast<HBITMAP>(CopyImage(hBitmap, IMAGE_BITMAP, 0, 0, LR_COPYRETURNORG));
if (!hbmCopy) return false;
```

### Why We Must Duplicate the Handle
- Under the Win32 API contract, when `SetClipboardData` succeeds, **the Windows OS takes permanent ownership of the handle**.
- Windows is now responsible for freeing that memory whenever another application copies something new to the clipboard.
- **The Bug We Avoided**: If FocusSnap passed our original `hBitmap` to the clipboard and then called `DeleteObject(hBitmap)` (or if GDI+ tried to save it simultaneously), we would be attempting to read or destroy memory that belongs to the operating system, triggering access violations or corrupted clipboard data.
- **`CopyImage(..., LR_COPYRETURNORG)`**: Creates a bitwise duplicate in memory. The OS receives ownership of `hbmCopy`, while FocusSnap retains total control over the original `hBitmap` to encode it to disk.

---

## 2. The Atomic Clipboard Transaction

```cpp
if (!OpenClipboard(hwndOwner)) {
    DeleteObject(hbmCopy);
    return false;
}

EmptyClipboard();
HANDLE hData = SetClipboardData(CF_BITMAP, hbmCopy);
CloseClipboard();
```

1. **`OpenClipboard(hwndOwner)`**:
   - Requests the system-wide clipboard lock, binding access to our window handle.
   - If another process (e.g. a clipboard history tool) currently holds the lock, `OpenClipboard` returns `FALSE`. We safely delete `hbmCopy` to prevent a memory leak and exit.
2. **`EmptyClipboard()`**:
   - Empties all existing data formats (text, HTML, files) and assigns clipboard ownership to our window.
3. **`SetClipboardData(CF_BITMAP, hbmCopy)`**:
   - Publishes the duplicate bitmap under the standard format identifier `CF_BITMAP` ($2$).
   - Any application supporting image pasting (Paint, Word, Discord, Slack, Photoshop) immediately recognizes this standard format.
4. **`CloseClipboard()`**:
   - Releases the lock immediately. Leaving the clipboard open would freeze clipboard operations system-wide.
