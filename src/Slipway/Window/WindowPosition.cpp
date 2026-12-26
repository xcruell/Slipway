#include "pch.h"
#include "Slipway/Window/WindowPosition.h"

namespace slipway
{

namespace
{

ScreenArea AreaOf(const RECT& rectangle)
{
    return {rectangle.left, rectangle.top, rectangle.right - rectangle.left,
            rectangle.bottom - rectangle.top};
}

WINDOWPLACEMENT PlacementOf(HWND window)
{
    WINDOWPLACEMENT placement{.length = sizeof(WINDOWPLACEMENT)};
    THROW_IF_WIN32_BOOL_FALSE(GetWindowPlacement(window, &placement));
    return placement;
}

// The parts of all screens that the taskbar leaves free. The main screen comes first.
std::vector<ScreenArea> WorkAreas()
{
    std::vector<ScreenArea> areas;
    const auto add = [](HMONITOR monitor, HDC, RECT*, LPARAM target) noexcept -> BOOL {
        MONITORINFO info{.cbSize = sizeof(MONITORINFO)};
        // A screen may be switched off at this very moment.
        if (GetMonitorInfoW(monitor, &info))
        {
            auto& found = *reinterpret_cast<std::vector<ScreenArea>*>(target);
            const bool isMain = WI_IsFlagSet(info.dwFlags, MONITORINFOF_PRIMARY);
            found.insert(isMain ? found.begin() : found.end(), AreaOf(info.rcWork));
        }
        return TRUE;
    };
    THROW_IF_WIN32_BOOL_FALSE(EnumDisplayMonitors(nullptr, nullptr, add, reinterpret_cast<LPARAM>(&areas)));
    THROW_HR_IF(HRESULT_FROM_WIN32(ERROR_INVALID_MONITOR_HANDLE), areas.empty());
    return areas;
}

// Whether another window of this kind is exactly there and would be hidden.
bool IsTaken(HWND window, const ScreenArea& bounds)
{
    struct Search
    {
        HWND window;
        const ScreenArea& bounds;
        std::array<wchar_t, 64> kind;
        bool isFound;
    };
    Search search{window, bounds, {}, false};
    THROW_LAST_ERROR_IF(GetClassNameW(window, search.kind.data(), static_cast<int>(search.kind.size())) == 0);
    const auto compare = [](HWND other, LPARAM parameter) noexcept -> BOOL {
        auto& wanted = *reinterpret_cast<Search*>(parameter);
        std::array<wchar_t, 64> kind{};
        RECT rectangle{};
        if (other != wanted.window && IsWindowVisible(other) && !IsIconic(other) &&
            GetClassNameW(other, kind.data(), static_cast<int>(kind.size())) != 0 && kind == wanted.kind &&
            GetWindowRect(other, &rectangle) && AreaOf(rectangle) == wanted.bounds)
        {
            wanted.isFound = true;
        }
        return TRUE;
    };
    THROW_IF_WIN32_BOOL_FALSE(EnumWindows(compare, reinterpret_cast<LPARAM>(&search)));
    return search.isFound;
}

void MoveTo(HWND window, const ScreenArea& bounds)
{
    const auto move = [&] {
        THROW_IF_WIN32_BOOL_FALSE(SetWindowPos(window, nullptr, bounds.left, bounds.top, bounds.width,
                                               bounds.height,
                                               SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_NOACTIVATE));
    };
    move();
    // On a screen with another scale, the window has just changed its size to match.
    move();
}

} // namespace

SavedWindow ReadPosition(HWND window)
{
    const WINDOWPLACEMENT placement = PlacementOf(window);
    const bool isMinimized = IsIconic(window);
    const bool isMaximized =
        isMinimized ? WI_IsFlagSet(placement.flags, WPF_RESTORETOMAXIMIZED) : IsZoomed(window) != FALSE;
    if (!isMinimized && !isMaximized)
    {
        // Also right while the window is docked to an edge of the screen.
        RECT bounds{};
        THROW_IF_WIN32_BOOL_FALSE(GetWindowRect(window, &bounds));
        return {AreaOf(bounds), false};
    }
    // Windows counts these from the free part of the screen instead of its corner.
    RECT bounds = placement.rcNormalPosition;
    MONITORINFO info{.cbSize = sizeof(MONITORINFO)};
    THROW_IF_WIN32_BOOL_FALSE(GetMonitorInfoW(MonitorFromRect(&bounds, MONITOR_DEFAULTTONEAREST), &info));
    OffsetRect(&bounds, info.rcWork.left - info.rcMonitor.left, info.rcWork.top - info.rcMonitor.top);
    return {AreaOf(bounds), isMaximized};
}

void RestorePosition(HWND window, const SavedWindow& saved)
{
    const std::vector<ScreenArea> screens = WorkAreas();
    ScreenArea bounds = FitToScreens(saved.bounds, screens);
    constexpr int MostSteps = 10;
    constexpr int StepLength = 28;
    const int step = MulDiv(StepLength, static_cast<int>(GetDpiForWindow(window)), USER_DEFAULT_SCREEN_DPI);
    for (int count = 0; count < MostSteps && !saved.isMaximized && IsTaken(window, bounds); ++count)
    {
        bounds = FitToScreens({bounds.left + step, bounds.top + step, bounds.width, bounds.height}, screens);
    }
    MoveTo(window, bounds);
    if (saved.isMaximized)
    {
        WINDOWPLACEMENT placement = PlacementOf(window);
        placement.showCmd = SW_SHOWMAXIMIZED;
        THROW_IF_WIN32_BOOL_FALSE(SetWindowPlacement(window, &placement));
    }
}

} // namespace slipway
