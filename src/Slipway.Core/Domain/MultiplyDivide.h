#pragma once

#include <cstdint>

namespace slipway
{

// (a * b + rest) / c, rounded down only at the end. All values are at least 0, c is more.
[[nodiscard]] int64_t MultiplyDivide(int64_t a, int64_t b, int64_t c, int64_t rest = 0) noexcept;

} // namespace slipway
