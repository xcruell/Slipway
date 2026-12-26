#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace slipway
{

struct PixelSize
{
    int width{};
    int height{};

    [[nodiscard]] bool operator==(const PixelSize&) const = default;
};

constexpr int BytesPerPixel = 4;

[[nodiscard]] constexpr size_t ByteCount(PixelSize size) noexcept
{
    return static_cast<size_t>(size.width) * static_cast<size_t>(size.height) * BytesPerPixel;
}

// Premultiplied BGRA, top row first, without padding.
struct Picture
{
    PixelSize size;
    std::vector<uint8_t> pixels;
};

} // namespace slipway
