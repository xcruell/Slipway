#pragma once

#include <optional>
#include <vector>

#include "Slipway.Core/Language/Texts.h"
#include "Slipway.Core/Themes/GlassMaterial.h"

namespace slipway
{

// What the surfaces of the window are made of. Works with every color style.
struct WindowTheme
{
    // How much of its color a surface has. 255 hides everything behind it. On frosted glass, the color is
    // white.
    struct Levels
    {
        uint8_t window{255};
        uint8_t pane{255};
        uint8_t card{255};
        uint8_t surface{255};
        // Below the mouse.
        uint8_t highlight{255};
        uint8_t selection{255};
        uint8_t dialog{255};
        uint8_t popup{255};
        // See GlassMaterial, for the desktop behind the window.
        float darkest{0};
        float lightest{1};
        // How bright the two lights are, compared to those of the color style.
        double glow{1};
        // How far secondary text moves towards the color of primary text.
        double textEmphasis{};
    };

    // Stored in the settings, must never change.
    std::wstring_view id;
    Phrase<> Texts::* name;
    // Whether the background image lies behind the panes, and both lights in front of them. Otherwise, only
    // the light in the corner and the image are in front.
    bool isClear{};
    bool isFrosted{};
    // See GlassMaterial.
    float saturation{1};
    // For the desktop behind the window, and for the window behind dialogs and menus.
    float windowBlur{};
    float panelBlur{};
    // How much of the desktop is visible without tint and limits, from 0 to 1. Dialogs and menus keep both.
    double openness{};
    Levels dark;
    Levels light;
};

// How the user wants glass to be.
struct GlassLook
{
    // Smaller values hide more of what lies behind. The standard shows as much as readable text allows,
    // whatever that is. Above it, nobody can guarantee that.
    static constexpr double LowestClarity = 0;
    static constexpr double HighestClarity = 1;
    double clarity{0.5};
    // 1 is what the theme intends.
    static constexpr double LowestBlur = 0;
    static constexpr double HighestBlur = 2;
    double blur{1};
};
// Themes without glass stay as they are.
[[nodiscard]] WindowTheme Adjust(const WindowTheme& theme, const GlassLook& look) noexcept;

// All themes in the order in which they are offered. The first one is the standard.
[[nodiscard]] std::span<const WindowTheme> WindowThemes() noexcept;

// The colors of a palette after a theme has changed them. Their alpha says how clear they are.
struct ThemedPalette
{
    ColorPalette colors;
    // Behind everything in the window. Completely transparent if the desktop is visible there.
    ColorValue window;
    std::optional<GlassMaterial> desktop;
    // The large areas behind files and pages.
    ColorValue pane;
    GlassMaterial dialog;
    // On a pane, for groups that belong together.
    ColorValue card;
    // Panels, and menus that extend beyond the window. Always opaque.
    ColorValue popup;
    // Menus inside the window.
    GlassMaterial popupGlass;
};
[[nodiscard]] ThemedPalette ApplyTheme(const WindowTheme& theme, const ColorPalette& palette,
                                       bool isDark) noexcept;

// Everything that text can lie on, including the brightest points of the two lights, and a desktop of any
// color behind the window. Without a background image.
[[nodiscard]] std::vector<ColorValue> TextBackgrounds(const WindowTheme& theme, const ThemedPalette& palette);

} // namespace slipway
