// No WinUI: the tests check whether text on glass is readable.
#include "Slipway.Core/Themes/GlassMaterial.h"

#include <algorithm>
#include <cmath>

namespace slipway
{

namespace
{

// How much red, green and blue contribute to the brightness of a color.
constexpr std::array<float, 3> Brightness{0.2126f, 0.7152f, 0.0722f};

} // namespace

std::array<float, 20> SaturationMatrix(const GlassMaterial& glass) noexcept
{
    std::array<float, 20> matrix{};
    for (size_t output = 0; output < 3; ++output)
    {
        for (size_t input = 0; input < 3; ++input)
        {
            matrix[input * 4 + output] =
                (input == output ? glass.saturation : 0) + (1 - glass.saturation) * Brightness[input];
        }
    }
    matrix[15] = 1;
    return matrix;
}

GlassLevels LevelsOf(const GlassMaterial& glass) noexcept
{
    const float tint = glass.tint.alpha / 255.0f;
    const float rest = 1 - tint;
    const std::array<uint8_t, 3> tintColor{glass.tint.red, glass.tint.green, glass.tint.blue};
    GlassLevels levels;
    for (size_t channel = 0; channel < tintColor.size(); ++channel)
    {
        levels.slopes[channel] = rest * (glass.lightest - glass.darkest);
        levels.offsets[channel] = rest * glass.darkest + tint * tintColor[channel] / 255.0f;
    }
    levels.slopes[3] = rest;
    levels.offsets[3] = tint;
    return levels;
}

ColorValue SeeThrough(const GlassMaterial& glass, ColorValue behind) noexcept
{
    const std::array<float, 20> saturation = SaturationMatrix(glass);
    const GlassLevels levels = LevelsOf(glass);
    const std::array<float, 3> input{behind.red / 255.0f, behind.green / 255.0f, behind.blue / 255.0f};
    const auto channel = [&](size_t output) {
        float value = 0;
        for (size_t row = 0; row < input.size(); ++row)
        {
            value += input[row] * saturation[row * 4 + output];
        }
        value = std::clamp(value, 0.0f, 1.0f) * levels.slopes[output] + levels.offsets[output];
        return static_cast<uint8_t>(std::lround(std::clamp(value, 0.0f, 1.0f) * 255));
    };
    return {255, channel(0), channel(1), channel(2)};
}

} // namespace slipway
