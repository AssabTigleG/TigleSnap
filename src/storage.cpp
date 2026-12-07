#include "storage.hpp"
#include "strutil.hpp"
#include <shlobj.h>
#include <gdiplus.h>

#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")

namespace FocusSnap {

using FnGdiplusStartup = Gdiplus::Status(WINAPI*)(ULONG_PTR*, const Gdiplus::GdiplusStartupInput*, Gdiplus::GdiplusStartupOutput*);
using FnGdiplusShutdown = void(WINAPI*)(ULONG_PTR);
using FnGdipGetImageEncodersSize = Gdiplus::GpStatus(WINGDIPAPI*)(UINT*, UINT*);
using FnGdipGetImageEncoders = Gdiplus::GpStatus(WINGDIPAPI*)(UINT, UINT, Gdiplus::ImageCodecInfo*);
using FnGdipCreateBitmapFromHBITMAP = Gdiplus::GpStatus(WINGDIPAPI*)(HBITMAP, HPALETTE, Gdiplus::GpBitmap**);
using FnGdipSaveImageToFile = Gdiplus::GpStatus(WINGDIPAPI*)(Gdiplus::GpImage*, GDIPCONST WCHAR*, GDIPCONST CLSID*, GDIPCONST Gdiplus::EncoderParameters*);
using FnGdipDisposeImage = Gdiplus::GpStatus(WINGDIPAPI*)(Gdiplus::GpImage*);

static int GetEncoderClsid(FnGdipGetImageEncodersSize fnSize, FnGdipGetImageEncoders fnEncoders,
                           const WCHAR* format, CLSID* pClsid) {
    UINT num = 0;
    UINT size = 0;

    fnSize(&num, &size);
    if (size == 0) {
        return -1;
    }

    auto* pImageCodecInfo = static_cast<Gdiplus::ImageCodecInfo*>(HeapAlloc(GetProcessHeap(), 0, size));
    if (!pImageCodecInfo) {
        return -1;
    }

    int result = -1;
    if (fnEncoders(num, size, pImageCodecInfo) == Gdiplus::Ok) {
        for (UINT j = 0; j < num; ++j) {
            if (StrEq(pImageCodecInfo[j].MimeType, format)) {
                *pClsid = pImageCodecInfo[j].Clsid;
                result = static_cast<int>(j);
                break;
            }
        }
    }

    HeapFree(GetProcessHeap(), 0, pImageCodecInfo);
    return result;
}

static bool FileExists(const wchar_t* path) {
    return GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES;
}

bool GetScreenshotsDirectory(wchar_t* outDir, size_t outDirCount, const wchar_t* customDir) {
    if (!outDir || outDirCount == 0) {
        return false;
    }

    if (customDir && customDir[0] != L'\0') {
        StrCopy(outDir, outDirCount, customDir);
        size_t len = StrLen(outDir);
        if (len > 3 && (outDir[len - 1] == L'\\' || outDir[len - 1] == L'/')) {
            outDir[len - 1] = L'\0';
        }
    } else {
        PWSTR desktopPath = nullptr;
        HRESULT hr = SHGetKnownFolderPath(FOLDERID_Desktop, 0, NULL, &desktopPath);
        if (FAILED(hr) || !desktopPath) {
            StrCopy(outDir, outDirCount, L".\\Screenshots");
        } else {
            wsprintfW(outDir, L"%s\\Screenshots", desktopPath);
            CoTaskMemFree(desktopPath);
        }
    }

    CreateDirectoryW(outDir, nullptr);
    return true;
}

bool GenerateScreenshotFilePath(wchar_t* outPath, size_t outPathCount,
                                const wchar_t* customDir,
                                const wchar_t* ext,
                                const wchar_t* prefix) {
    if (!outPath || outPathCount == 0) {
        return false;
    }

    const wchar_t* safeExt = (ext && ext[0] != L'\0') ? ext : L"png";
    const wchar_t* safePrefix = (prefix && prefix[0] != L'\0') ? prefix : L"screenshot";

    wchar_t folder[MAX_PATH] = {};
    if (!GetScreenshotsDirectory(folder, MAX_PATH, customDir)) {
        return false;
    }

    SYSTEMTIME st;
    GetLocalTime(&st);

    wsprintfW(outPath, L"%s\\%s_%04d%02d%02d_%02d%02d%02d.%s",
              folder, safePrefix, st.wYear, st.wMonth, st.wDay,
              st.wHour, st.wMinute, st.wSecond, safeExt);

    // In case multiple screenshots are taken within the same second
    if (FileExists(outPath)) {
        for (int counter = 1; counter < 1000; ++counter) {
            wsprintfW(outPath, L"%s\\%s_%04d%02d%02d_%02d%02d%02d_%d.%s",
                      folder, safePrefix, st.wYear, st.wMonth, st.wDay,
                      st.wHour, st.wMinute, st.wSecond, counter, safeExt);
            if (!FileExists(outPath)) {
                break;
            }
        }
    }

    return true;
}

bool SaveBitmapToFile(HBITMAP hBitmap, const wchar_t* filePath, const wchar_t* format) {
    if (!hBitmap || !filePath) {
        return false;
    }

    HMODULE hGdiPlus = LoadLibraryW(L"gdiplus.dll");
    if (!hGdiPlus) {
        return false;
    }

    auto fnStartup = reinterpret_cast<FnGdiplusStartup>(GetProcAddress(hGdiPlus, "GdiplusStartup"));
    auto fnShutdown = reinterpret_cast<FnGdiplusShutdown>(GetProcAddress(hGdiPlus, "GdiplusShutdown"));
    auto fnGetSize = reinterpret_cast<FnGdipGetImageEncodersSize>(GetProcAddress(hGdiPlus, "GdipGetImageEncodersSize"));
    auto fnGetEncoders = reinterpret_cast<FnGdipGetImageEncoders>(GetProcAddress(hGdiPlus, "GdipGetImageEncoders"));
    auto fnCreateBmp = reinterpret_cast<FnGdipCreateBitmapFromHBITMAP>(GetProcAddress(hGdiPlus, "GdipCreateBitmapFromHBITMAP"));
    auto fnSave = reinterpret_cast<FnGdipSaveImageToFile>(GetProcAddress(hGdiPlus, "GdipSaveImageToFile"));
    auto fnDispose = reinterpret_cast<FnGdipDisposeImage>(GetProcAddress(hGdiPlus, "GdipDisposeImage"));

    if (!fnStartup || !fnShutdown || !fnGetSize || !fnGetEncoders || !fnCreateBmp || !fnSave || !fnDispose) {
        FreeLibrary(hGdiPlus);
        return false;
    }

    const wchar_t* mimeType = (format && (StrEqI(format, L"jpg") || StrEqI(format, L"jpeg")))
        ? L"image/jpeg"
        : L"image/png";

    ULONG_PTR gdiplusToken = 0;
    Gdiplus::GdiplusStartupInput gdiplusStartupInput;
    if (fnStartup(&gdiplusToken, &gdiplusStartupInput, nullptr) != Gdiplus::Ok) {
        FreeLibrary(hGdiPlus);
        return false;
    }

    bool saved = false;
    CLSID encoderClsid;
    if (GetEncoderClsid(fnGetSize, fnGetEncoders, mimeType, &encoderClsid) >= 0) {
        Gdiplus::GpBitmap* gpBitmap = nullptr;
        if (fnCreateBmp(hBitmap, nullptr, &gpBitmap) == Gdiplus::Ok && gpBitmap) {
            saved = (fnSave(gpBitmap, filePath, &encoderClsid, nullptr) == Gdiplus::Ok);
            fnDispose(gpBitmap);
        }
    }

    fnShutdown(gdiplusToken);
    FreeLibrary(hGdiPlus);
    return saved;
}

} // namespace FocusSnap
