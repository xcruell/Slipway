#pragma once

#include <array>

#include "Slipway.Core/Themes/ColorStyles.h"

namespace slipway
{

// What glass does with everything behind it.
struct GlassMaterial
{
    // Laid over it. Its alpha says how much of it is left.
    ColorValue tint;
    // Black and white behind the glass become these shades of gray, and all other colors something in
    // between. Keeps text readable, whatever lies behind.
    float darkest{0};
    float lightest{1};
    // More than 1 makes colors stronger, which the blur would otherwise wash out.
    float saturation{1};
    // The radius of the blur in pixels.
    float blur{};

    [[nodiscard]] bool operator==(const GlassMaterial&) const = default;
};

// The first step of the glass, as Direct2D expects it: one row for each of the inputs red, green, blue, alpha
// and 1.
[[nodiscard]] std::array<float, 20> SaturationMatrix(const GlassMaterial& glass) noexcept;

// The second step: red, green, blue and alpha are multiplied with a slope, and the offset is added.
struct GlassLevels
{
    std::array<float, 4> slopes{};
    std::array<float, 4> offsets{};
};
[[nodiscard]] GlassLevels LevelsOf(const GlassMaterial& glass) noexcept;

// The color that is visible through the glass where everything behind it is this one.
[[nodiscard]] ColorValue SeeThrough(const GlassMaterial& glass, ColorValue behind) noexcept;

} // namespace slipway
