#include "Slipway.Core/Themes/DesktopWallpaper.h"

#include <algorithm>
#include <cmath>
#include <format>

#include <Windows.h>
#include <ShObjIdl_core.h>
#include <wil/com.h>
#include <wil/resource.h>
#include <wil/result.h>

#include "Slipway.Core/Platform/ImageFile.h"
#include "Slipway.Core/Platform/LocalContent.h"

namespace slipway
{

namespace
{

// One pixel of the result stands for a square of this many on the screen. Nobody can see that after blurring.
constexpr int Reduction = 16;
// Of the blur, in pixels of the result.
constexpr double Deviation = 2.5;

struct Monitor
{
    ScreenArea area;
    // Empty if the desktop has only a color.
    std::wstring path;
};

struct Desktop
{
    std::vector<Monitor> monitors;
    WallpaperFit fit{};
    COLORREF color{};
};

WallpaperFit ToFit(DESKTOP_WALLPAPER_POSITION position)
{
    switch (position)
    {
    case DWPOS_CENTER:
        return WallpaperFit::Center;
    case DWPOS_TILE:
        return WallpaperFit::Tile;
    case DWPOS_STRETCH:
        return WallpaperFit::Stretch;
    case DWPOS_FIT:
        return WallpaperFit::Fit;
    case DWPOS_SPAN:
        return WallpaperFit::Span;
    case DWPOS_FILL:
    default:
        return WallpaperFit::Fill;
    }
}

Result<Desktop> ReadDesktop()
try
{
    // Lives in the process of the desktop.
    const auto wallpaper =
        wil::CoCreateInstance<IDesktopWallpaper>(CLSID_DesktopWallpaper, CLSCTX_LOCAL_SERVER);
    Desktop desktop;
    DESKTOP_WALLPAPER_POSITION position{};
    THROW_IF_FAILED(wallpaper->GetPosition(&position));
    desktop.fit = ToFit(position);
    THROW_IF_FAILED(wallpaper->GetBackgroundColor(&desktop.color));
    UINT count = 0;
    THROW_IF_FAILED(wallpaper->GetMonitorDevicePathCount(&count));
    for (UINT index = 0; index < count; ++index)
    {
        wil::unique_cotaskmem_string id;
        THROW_IF_FAILED(wallpaper->GetMonitorDevicePathAt(index, &id));
        RECT bounds{};
        // Windows also lists monitors that are not connected any more. They have no place.
        if (wallpaper->GetMonitorRECT(id.get(), &bounds) != S_OK || IsRectEmpty(&bounds))
        {
            continue;
        }
        wil::unique_cotaskmem_string path;
        THROW_IF_FAILED(wallpaper->GetWallpaper(id.get(), &path));
        desktop.monitors.push_back(
            {{bounds.left, bounds.top, bounds.right - bounds.left, bounds.bottom - bounds.top},
             path ? path.get() : L""});
    }
    return desktop;
}
catch (const wil::ResultException& error)
{
    return FileError::FromHresult(error.GetErrorCode(), {});
}

std::wstring Describe(const Desktop& desktop)
{
    std::wstring text = std::format(L"{} {:06X}", static_cast<int>(desktop.fit), desktop.color);
    for (const Monitor& monitor : desktop.monitors)
    {
        WIN32_FILE_ATTRIBUTE_DATA file{};
        // Fails for a color, and for a picture that has been deleted. The time then stays 0.
        GetFileAttributesExW(monitor.path.c_str(), GetFileExInfoStandard, &file);
        text += std::format(L"|{} {} {} {} {} {}", monitor.area.left, monitor.area.top, monitor.area.width,
                            monitor.area.height, file.ftLastWriteTime.dwLowDateTime, monitor.path);
    }
    return text;
}

ScreenArea Surround(const std::vector<Monitor>& monitors)
{
    RECT all{};
    for (const Monitor& monitor : monitors)
    {
        const ScreenArea& area = monitor.area;
        const RECT bounds{area.left, area.top, area.left + area.width, area.top + area.height};
        UnionRect(&all, &all, &bounds);
    }
    return {all.left, all.top, all.right - all.left, all.bottom - all.top};
}

struct LoadedPicture
{
    Picture picture;
    PixelSize originalSize;
};

// Empty if there is no picture, or if it cannot be shown. Windows shows only the color then as well.
std::optional<LoadedPicture> LoadPicture(const std::wstring& path)
{
    const DWORD attributes = GetFileAttributesW(path.c_str());
    if (path.empty() || attributes == INVALID_FILE_ATTRIBUTES || !HasLocalContent(attributes))
    {
        return std::nullopt;
    }
    constexpr int LongerSide = 256;
    const auto file = ImageFile::Open(path);
    auto picture = file ? file->Scale(LongerSide) : std::nullopt;
    return picture ? std::optional{LoadedPicture{std::move(*picture), file->Size()}} : std::nullopt;
}

void DrawPicture(const Picture& picture, const ScreenArea& place, bool repeats, const ScreenArea& monitor,
                 Picture& canvas)
{
    // Where a pixel of the canvas lies in the picture, or -1.
    const auto find = [&](int pixel, int monitorStart, int start, int length, int pictureLength) {
        int position = monitorStart + pixel * Reduction + Reduction / 2 - start;
        if (repeats)
        {
            position = (position % length + length) % length;
        }
        return position < 0 || position >= length
                   ? -1
                   : static_cast<int>(static_cast<int64_t>(position) * pictureLength / length);
    };
    for (int y = 0; y < canvas.size.height; ++y)
    {
        const int row = find(y, monitor.top, place.top, place.height, picture.size.height);
        for (int x = 0; x < canvas.size.width; ++x)
        {
            const int column = find(x, monitor.left, place.left, place.width, picture.size.width);
            if (row < 0 || column < 0)
            {
                continue;
            }
            const uint8_t* const from =
                picture.pixels.data() +
                (static_cast<size_t>(row) * picture.size.width + column) * BytesPerPixel;
            uint8_t* const to =
                canvas.pixels.data() + (static_cast<size_t>(y) * canvas.size.width + x) * BytesPerPixel;
            for (int channel = 0; channel < 3; ++channel)
            {
                // Transparent pictures lie on the color of the desktop.
                to[channel] = static_cast<uint8_t>(from[channel] + to[channel] * (255 - from[3]) / 255);
            }
        }
    }
}

// In one direction: step is the distance to the next pixel in it, and lineStep the one to the next line.
void BlurLines(std::vector<uint8_t>& pixels, int length, int step, int lines, int lineStep)
{
    constexpr int Radius = static_cast<int>(3 * Deviation);
    std::vector<double> weights;
    for (int distance = 0; distance <= Radius; ++distance)
    {
        weights.push_back(std::exp(-distance * distance / (2 * Deviation * Deviation)));
    }
    std::vector<uint8_t> line(static_cast<size_t>(length) * BytesPerPixel);
    for (int index = 0; index < lines; ++index)
    {
        uint8_t* const start = pixels.data() + static_cast<size_t>(index) * lineStep * BytesPerPixel;
        for (int position = 0; position < length; ++position)
        {
            std::copy_n(start + static_cast<size_t>(position) * step * BytesPerPixel, BytesPerPixel,
                        line.data() + static_cast<size_t>(position) * BytesPerPixel);
        }
        for (int position = 0; position < length; ++position)
        {
            for (int channel = 0; channel < 3; ++channel)
            {
                double sum = 0;
                double weight = 0;
                for (int distance = -Radius; distance <= Radius; ++distance)
                {
                    // Continues the edge, so that it does not fade out.
                    const int neighbor = std::clamp(position + distance, 0, length - 1);
                    const double part = weights[std::abs(distance)];
                    sum += part * line[static_cast<size_t>(neighbor) * BytesPerPixel + channel];
                    weight += part;
                }
                start[static_cast<size_t>(position) * step * BytesPerPixel + channel] =
                    static_cast<uint8_t>(std::lround(sum / weight));
            }
        }
    }
}

BlurredDesktop Draw(const Monitor& monitor, const Desktop& desktop, const ScreenArea& allMonitors)
{
    BlurredDesktop result{.monitor = monitor.area};
    Picture& canvas = result.picture;
    canvas.size = {std::max(1, monitor.area.width / Reduction), std::max(1, monitor.area.height / Reduction)};
    for (int count = canvas.size.width * canvas.size.height; count > 0; --count)
    {
        canvas.pixels.insert(canvas.pixels.end(), {GetBValue(desktop.color), GetGValue(desktop.color),
                                                   GetRValue(desktop.color), uint8_t{255}});
    }
    if (const auto picture = LoadPicture(monitor.path))
    {
        const ScreenArea place =
            PlaceWallpaper(desktop.fit, picture->originalSize, monitor.area, allMonitors);
        DrawPicture(picture->picture, place, desktop.fit == WallpaperFit::Tile, monitor.area, canvas);
        BlurLines(canvas.pixels, canvas.size.width, 1, canvas.size.height, canvas.size.width);
        BlurLines(canvas.pixels, canvas.size.height, canvas.size.width, canvas.size.width, 1);
    }
    return result;
}

} // namespace

ScreenArea PlaceWallpaper(WallpaperFit fit, PixelSize picture, const ScreenArea& monitor,
                          const ScreenArea& allMonitors)
{
    if (fit == WallpaperFit::Tile)
    {
        return {monitor.left, monitor.top, picture.width, picture.height};
    }
    if (fit == WallpaperFit::Stretch)
    {
        return monitor;
    }
    const ScreenArea& frame = fit == WallpaperFit::Span ? allMonitors : monitor;
    const double toWidth = static_cast<double>(frame.width) / picture.width;
    const double toHeight = static_cast<double>(frame.height) / picture.height;
    const double scale = fit == WallpaperFit::Center ? 1
                         : fit == WallpaperFit::Fit  ? std::min(toWidth, toHeight)
                                                     : std::max(toWidth, toHeight);
    const int width = std::max(1, static_cast<int>(std::lround(picture.width * scale)));
    const int height = std::max(1, static_cast<int>(std::lround(picture.height * scale)));
    return {frame.left + (frame.width - width) / 2, frame.top + (frame.height - height) / 2, width, height};
}

DesktopWallpaper::DesktopWallpaper(ShellThread& thread) noexcept : m_thread{thread} {}

void DesktopWallpaper::Read(std::wstring known, std::function<void(Result<Picture> picture)> completed) const
{
    m_thread.Post([known = std::move(known), completed = std::move(completed)] {
        const Result<Desktop> found = ReadDesktop();
        if (!found.HasValue())
        {
            completed(found.Error());
            return;
        }
        const Desktop& desktop = found.Value();
        Picture picture{.description = Describe(desktop)};
        if (picture.description == known)
        {
            return;
        }
        const ScreenArea allMonitors = Surround(desktop.monitors);
        for (const Monitor& monitor : desktop.monitors)
        {
            picture.desktops.push_back(Draw(monitor, desktop, allMonitors));
        }
        completed(std::move(picture));
    });
}

} // namespace slipway
