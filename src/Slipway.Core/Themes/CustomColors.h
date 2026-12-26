#pragma once

#include <cstdint>
#include <optional>

namespace slipway
{

// The color style that the user puts together. Every color is 0xRRGGBB.
struct CustomColors
{
    uint32_t primary{};
    // The second light, in the lower corner of the window. Empty: like primary.
    std::optional<uint32_t> second;
    uint32_t background{};
    uint32_t text{};
    uint32_t subtext{};

    [[nodiscard]] bool operator==(const CustomColors&) const = default;
};

} // namespace slipway
