#pragma once

#include <vector>

#include "Slipway.Core/Domain/ScreenArea.h"

namespace slipway
{

// Where a window was when it was closed.
struct SavedWindow
{
    // Its size while it is not maximized.
    ScreenArea bounds;
    bool isMaximized{};

    [[nodiscard]] friend bool operator==(const SavedWindow&, const SavedWindow&) = default;
};

// Leaves a window alone that is completely visible, also across several screens. Otherwise moves it into the
// screen that shows most of it, or into the first one, and makes it smaller if necessary. For screens that
// were removed or changed since. screens must not be empty.
[[nodiscard]] ScreenArea FitToScreens(const ScreenArea& window, const std::vector<ScreenArea>& screens);

} // namespace slipway
