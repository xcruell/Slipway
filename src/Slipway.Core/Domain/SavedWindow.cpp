#include "Slipway.Core/Domain/SavedWindow.h"

#include <algorithm>
#include <cstdint>

namespace slipway
{

namespace
{

int64_t SharedPixels(const ScreenArea& left, const ScreenArea& right)
{
    const int64_t width =
        std::min(left.left + left.width, right.left + right.width) - std::max(left.left, right.left);
    const int64_t height =
        std::min(left.top + left.height, right.top + right.height) - std::max(left.top, right.top);
    return width > 0 && height > 0 ? width * height : 0;
}

} // namespace

ScreenArea FitToScreens(const ScreenArea& window, const std::vector<ScreenArea>& screens)
{
    int64_t visible = 0;
    const ScreenArea* best = &screens.front();
    for (const ScreenArea& screen : screens)
    {
        const int64_t shared = SharedPixels(window, screen);
        visible += shared;
        if (shared > SharedPixels(window, *best))
        {
            best = &screen;
        }
    }
    if (visible == SharedPixels(window, window))
    {
        return window;
    }
    const int width = std::min(window.width, best->width);
    const int height = std::min(window.height, best->height);
    return {std::clamp(window.left, best->left, best->left + best->width - width),
            std::clamp(window.top, best->top, best->top + best->height - height), width, height};
}

} // namespace slipway
