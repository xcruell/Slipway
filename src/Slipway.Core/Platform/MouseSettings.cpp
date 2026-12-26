#include "Slipway.Core/Platform/MouseSettings.h"

#include <Windows.h>
#include <wil/result.h>

namespace slipway
{

std::optional<int> WheelScrollLines()
{
    UINT lines = 0;
    THROW_IF_WIN32_BOOL_FALSE(SystemParametersInfoW(SPI_GETWHEELSCROLLLINES, 0, &lines, 0));
    if (lines == WHEEL_PAGESCROLL)
    {
        return std::nullopt;
    }
    return static_cast<int>(lines);
}

} // namespace slipway
