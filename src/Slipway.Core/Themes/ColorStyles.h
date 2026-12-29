#pragma once

#include <cstdint>
#include <span>
#include <string_view>

#include "Slipway.Core/Themes/CustomColors.h"

namespace slipway
{

struct ColorValue
{
    uint8_t alpha{};
    uint8_t red{};
    uint8_t green{};
    uint8_t blue{};

    [[nodiscard]] bool operator==(const ColorValue&) const = default;
};

// Every color by its meaning. Colors.xaml contains a brush with the same name for each.
struct ColorPalette
{
    ColorValue windowBackground;
    ColorValue surface;
    ColorValue surfaceHover;
    ColorValue textPrimary;
    ColorValue textSecondary;
    ColorValue selection;
    ColorValue track;
    ColorValue previewPlate;
    ColorValue accent;
    ColorValue danger;
    ColorValue onDanger;
    // The brightest point of the soft light in two corners of the window.
    ColorValue windowGlow;
    ColorValue cornerGlow;

    [[nodiscard]] bool operator==(const ColorPalette&) const = default;
};

struct ColorStyle
{
    // Stored in the settings, must never change.
    std::wstring_view id;
    std::wstring_view name;
    ColorPalette dark;
    ColorPalette light;
};

// All styles in the order in which they are offered. The first one is the standard.
[[nodiscard]] std::span<const ColorStyle> ColorStyles() noexcept;

// Works out all other colors from the ones the user has picked: primary for the accent and one of the two
// lights, second for the other light.
[[nodiscard]] ColorPalette CreatePalette(const CustomColors& colors) noexcept;
// What the user starts with, the colors of the standard style.
[[nodiscard]] CustomColors StandardCustomColors(bool isDark) noexcept;

// What is visible where top covers bottom. The alpha of bottom does not matter.
[[nodiscard]] ColorValue Blend(ColorValue top, ColorValue bottom) noexcept;
// A palette on the way from one to another. share goes from 0 to 1.
[[nodiscard]] ColorPalette Between(const ColorPalette& from, const ColorPalette& to, double share) noexcept;
// From 1 to 21, as defined by WCAG 2. Text should reach 4.5.
[[nodiscard]] double Contrast(ColorValue first, ColorValue second) noexcept;
constexpr double TextContrast = 4.5;

} // namespace slipway
