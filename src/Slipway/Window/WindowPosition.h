#pragma once

#include "Slipway.Core/Domain/SavedWindow.h"

namespace slipway
{

[[nodiscard]] SavedWindow ReadPosition(HWND window);
// Moves the window onto the screens that exist now, and beside other windows that are at the same place.
// A maximized one becomes visible with this call.
void RestorePosition(HWND window, const SavedWindow& saved);

} // namespace slipway
