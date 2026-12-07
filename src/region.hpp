#pragma once
#include <windows.h>
#include "capture.hpp"

namespace TigleSnap {

// Displays a fullscreen crosshair overlay over a frozen snapshot of the virtual desktop,
// allowing the user to drag-select a rectangular region.
// Returns CaptureResult with success=true and a cropped HBITMAP, or success=false if cancelled.
CaptureResult CaptureSelectedRegion(bool includeCursor = false);

// Re-captures an exact screen-space rectangle without showing the selection overlay.
CaptureResult CaptureRegionRect(const RECT& regionRect, bool includeCursor = false);

} // namespace TigleSnap
