#include "Slipway.Core/Platform/PerformanceCounter.h"

#include <Windows.h>

namespace slipway
{

int64_t CounterFrequency() noexcept
{
    LARGE_INTEGER frequency{};
    // Never fails since Windows XP.
    QueryPerformanceFrequency(&frequency);
    return frequency.QuadPart;
}

int64_t CurrentCounter() noexcept
{
    LARGE_INTEGER counter{};
    QueryPerformanceCounter(&counter);
    return counter.QuadPart;
}

} // namespace slipway
