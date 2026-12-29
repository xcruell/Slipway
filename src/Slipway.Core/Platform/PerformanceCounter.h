#pragma once

#include <cstdint>

namespace slipway
{

// Of QueryPerformanceCounter.
[[nodiscard]] int64_t CurrentCounter() noexcept;
[[nodiscard]] int64_t CounterFrequency() noexcept;

} // namespace slipway
