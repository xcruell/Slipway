#include "Slipway.Core/Domain/MultiplyDivide.h"

#include <intrin.h>

namespace slipway
{

int64_t MultiplyDivide(int64_t a, int64_t b, int64_t c, int64_t rest) noexcept
{
    uint64_t high = 0;
    const uint64_t product = _umul128(static_cast<uint64_t>(a), static_cast<uint64_t>(b), &high);
    const uint64_t low = product + static_cast<uint64_t>(rest);
    high += low < product ? 1 : 0;
    uint64_t remainder = 0;
    return static_cast<int64_t>(_udiv128(high, low, static_cast<uint64_t>(c), &remainder));
}

} // namespace slipway
