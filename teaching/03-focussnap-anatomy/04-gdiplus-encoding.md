# 04. FocusSnap Anatomy: Image Encoding & Storage

Line-by-line engineering breakdown of [`src/storage.cpp`](file:///c:/Users/AssabTigle/Documents/GitHub/C%2B%2B%20Projects/src/storage.cpp).

---

## Why GDI+ is Used for PNG Encoding

Traditional GDI (`gdi32.dll`) can only allocate and manipulate raw, uncompressed bitmaps (`.bmp`). A single 4K uncompressed bitmap consumes $\sim 33\text{ MB}$ of disk space.

Rather than linking a massive third-party library (like `libpng` or `zlib`, which would inflate our binary size and introduce build dependencies), FocusSnap uses **GDI+** (`gdiplus.dll`):
- Shipped with every copy of Windows since Windows XP.
- Built-in hardware-optimized deflate compression for PNG.
- Zero extra binary size overhead.

---

## 1. GDI+ Lifecycle Management

```cpp
static ULONG_PTR g_gdiplusToken = 0;

bool InitializeStorage() {
    Gdiplus::GdiplusStartupInput gdiplusStartupInput;
    Gdiplus::Status status = Gdiplus::GdiplusStartup(&g_gdiplusToken, &gdiplusStartupInput, nullptr);
    return (status == Gdiplus::Ok);
}

void ShutdownStorage() {
    if (g_gdiplusToken != 0) {
        Gdiplus::GdiplusShutdown(g_gdiplusToken);
        g_gdiplusToken = 0;
    }
}
```

- **`GdiplusStartup`**: Initializes the GDI+ background worker threads and image codecs, storing a numeric session token in `g_gdiplusToken`.
- **`GdiplusShutdown`**: Flushes pending file writes and cleanly releases GDI+ memory when the application exits.

---

## 2. Dynamic Codec Discovery (CLSIDs)

In Windows COM (Component Object Model) architecture, each encoder has a unique 128-bit **Class Identifier (CLSID)**. FocusSnap dynamically enumerates the installed system codecs to find the PNG encoder:

```cpp
static int GetEncoderClsid(const WCHAR* format, CLSID* pClsid) {
    UINT num = 0, size = 0;
    Gdiplus::GetImageEncodersSize(&num, &size);
    if (size == 0) return -1;

    std::vector<BYTE> buffer(size);
    auto* pImageCodecInfo = reinterpret_cast<Gdiplus::ImageCodecInfo*>(buffer.data());
    Gdiplus::GetImageEncoders(num, size, pImageCodecInfo);

    for (UINT j = 0; j < num; ++j) {
        if (wcscmp(pImageCodecInfo[j].MimeType, format) == 0) {
            *pClsid = pImageCodecInfo[j].Clsid;
            return static_cast<int>(j);
        }
    }
    return -1;
}
```

1. **`GetImageEncodersSize`**: Queries how many codecs exist and how many bytes of memory are required to store their metadata descriptors.
2. **`std::vector<BYTE> buffer(size)`**: Dynamically allocates a contiguous byte array to hold the array of `ImageCodecInfo` structs.
3. **`wcscmp(..., L"image/png")`**: Compares wide-character MIME types. When found, it copies the codec's 128-bit `CLSID` into `pClsid`.

---

## 3. Resolving the User's Desktop Path

Hardcoding `C:\Users\username\Desktop` is error-prone because users may relocate their Desktop folder to OneDrive or another drive.

FocusSnap uses the Windows Shell API:

```cpp
PWSTR desktopPath = nullptr;
HRESULT hr = SHGetKnownFolderPath(FOLDERID_Desktop, 0, NULL, &desktopPath);
// ...
CoTaskMemFree(desktopPath);
```

- **`SHGetKnownFolderPath(FOLDERID_Desktop, ...)`**: Queries the Windows Shell Registry for the exact localized path to the current user's Desktop.
- **`CoTaskMemFree`**: The Shell API allocates wide strings using the COM task allocator; we must free it using `CoTaskMemFree` to prevent a memory leak.
- **`std::filesystem::create_directories(dir)`**: Creates `Desktop\Screenshots` if it does not already exist.

---

## 4. PNG Encoding Execution

```cpp
bool SaveBitmapToPng(HBITMAP hBitmap, const std::wstring& filePath) {
    CLSID pngClsid;
    if (GetEncoderClsid(L"image/png", &pngClsid) < 0) return false;

    Gdiplus::Bitmap bitmap(hBitmap, nullptr);
    Gdiplus::Status status = bitmap.Save(filePath.c_str(), &pngClsid, nullptr);

    return (status == Gdiplus::Ok);
}
```

1. **`Gdiplus::Bitmap bitmap(hBitmap, nullptr)`**: Constructs a GDI+ image object directly referencing our GDI `HBITMAP`.
2. **`bitmap.Save(...)`**: Encodes the raw pixels into PNG format using DEFLATE compression and writes the binary stream directly to disk at `filePath`.
