#pragma once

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

} // namespace slipway
