#pragma once
#include <windows.h>

namespace TigleSnap {

// Writes the target screenshots directory into outDir (customDir if non-empty, else Desktop\Screenshots),
// creating the directory if necessary.
bool GetScreenshotsDirectory(wchar_t* outDir, size_t outDirCount, const wchar_t* customDir = nullptr);

// Generates a timestamped file path in the screenshots directory (e.g. code_YYYYMMDD_HHMMSS.png).
bool GenerateScreenshotFilePath(wchar_t* outPath, size_t outPathCount,
                                const wchar_t* customDir = nullptr,
                                const wchar_t* ext = L"png",
                                const wchar_t* prefix = nullptr);

// Saves an HBITMAP as PNG or JPEG, initializing and shutting down GDI+ on demand.
bool SaveBitmapToFile(HBITMAP hBitmap, const wchar_t* filePath, const wchar_t* format = L"png");

} // namespace TigleSnap
