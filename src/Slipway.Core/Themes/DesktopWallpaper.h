#pragma once

#include <functional>
#include <string>
#include <vector>

#include "Slipway.Core/Domain/Result.h"
#include "Slipway.Core/Platform/ShellThread.h"
#include "Slipway.Core/Domain/Picture.h"

namespace slipway
{

// A rectangle on the screen in physical pixels.
struct ScreenArea
{
    int left{};
    int top{};
    int width{};
    int height{};

    [[nodiscard]] bool operator==(const ScreenArea&) const = default;
};

// How Windows adapts the picture to the monitor.
enum class WallpaperFit
{
    Center,
    Tile,
    Stretch,
    Fit,
    Fill,
    // One picture over all monitors.
    Span,
};

// Where Windows shows a picture of this size. Parts outside of the monitor are cut off.
[[nodiscard]] ScreenArea PlaceWallpaper(WallpaperFit fit, PixelSize picture, const ScreenArea& monitor,
                                        const ScreenArea& allMonitors);

// The desktop of one monitor, blurred and therefore much smaller than the monitor.
struct BlurredDesktop
{
    ScreenArea monitor;
    Picture picture;
};

// Reads the background picture of the desktop, for glass that shows it.
class DesktopWallpaper
{
public:
    struct Picture
    {
        // Changes whenever the monitors or what they show change.
        std::wstring description;
        std::vector<BlurredDesktop> desktops;
    };

    explicit DesktopWallpaper(ShellThread& thread) noexcept;

    // completed runs on the given thread, and not at all if known still describes the desktop. Fails while
    // the Windows Explorer is not running, because the desktop belongs to it.
    void Read(std::wstring known, std::function<void(Result<Picture> picture)> completed) const;

private:
    ShellThread& m_thread;
};

} // namespace slipway
