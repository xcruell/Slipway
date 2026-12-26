// Only data, no WinUI: the tests check every theme with every style.
#include "Slipway.Core/Themes/WindowThemes.h"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace slipway
{

namespace
{

constexpr WindowTheme Themes[]{
    {.id = L"solid", .name = &Texts::solidTheme},
    {.id = L"glass",
     .name = &Texts::glassTheme,
     .isClear = true,
     .isFrosted = true,
     .saturation = 1.4f,
     .windowBlur = 24,
     .panelBlur = 30,
     .dark = {.window = 0x70,
              .pane = 0x0D,
              .card = 0x0D,
              .surface = 0x12,
              .highlight = 0x1C,
              .selection = 0x40,
              .dialog = 0xC0,
              .popup = 0x99,
              .darkest = 0.03f,
              .lightest = 0.32f,
              .glow = 0.45,
              .textEmphasis = 0.95},
     .light = {.window = 0x59,
               .pane = 0x59,
               .card = 0x4D,
               .surface = 0x66,
               .highlight = 0x99,
               .selection = 0x40,
               .dialog = 0xC0,
               .popup = 0x99,
               .darkest = 0.6f,
               .lightest = 1,
               .glow = 0.7,
               .textEmphasis = 0.8}},
};

ColorValue WithAlpha(ColorValue color, uint8_t alpha)
{
    color.alpha = alpha;
    return color;
}

} // namespace

std::span<const WindowTheme> WindowThemes() noexcept
{
    return Themes;
}

WindowTheme Adjust(const WindowTheme& theme, const GlassLook& look) noexcept
{
    WindowTheme adjusted = theme;
    adjusted.windowBlur *= static_cast<float>(look.blur);
    adjusted.panelBlur *= static_cast<float>(look.blur);
    constexpr double Standard = GlassLook{}.clarity;
    const double clarity = std::min(1.0, look.clarity / Standard);
    adjusted.openness = std::max(0.0, (look.clarity - Standard) / (GlassLook::HighestClarity - Standard));
    for (WindowTheme::Levels* levels : {&adjusted.dark, &adjusted.light})
    {
        for (uint8_t* level : {&levels->window, &levels->dialog, &levels->popup})
        {
            *level = static_cast<uint8_t>(std::lround(255 - (255 - *level) * clarity));
        }
    }
    return adjusted;
}

ThemedPalette ApplyTheme(const WindowTheme& theme, const ColorPalette& palette, bool isDark) noexcept
{
    const WindowTheme::Levels& levels = isDark ? theme.dark : theme.light;
    const auto brighten = [&](ColorValue light) {
        return WithAlpha(light, static_cast<uint8_t>(std::min(255.0, std::round(light.alpha * levels.glow))));
    };
    const auto frost = [&](ColorValue color, uint8_t alpha) {
        return theme.isFrosted ? ColorValue{alpha, 255, 255, 255} : WithAlpha(color, alpha);
    };
    // Behind the window as well as behind menus, there can be anything.
    const auto limit = [&](ColorValue tint, uint8_t alpha, float blur) {
        return GlassMaterial{.tint = WithAlpha(tint, alpha),
                             .darkest = levels.darkest,
                             .lightest = levels.lightest,
                             .saturation = theme.saturation,
                             .blur = blur};
    };
    ThemedPalette result{
        .colors = palette,
        .window = WithAlpha(palette.windowBackground, theme.isClear ? 0 : 255),
        .pane = frost(palette.surface, levels.pane),
        .dialog = {.tint = WithAlpha(palette.surface, levels.dialog), .blur = theme.panelBlur},
        .card = frost(palette.windowBackground, levels.card),
        .popup = palette.surface,
        .popupGlass = limit(palette.surface, levels.popup, theme.panelBlur)};
    // Even if it is opaque: setting up the glass again would take a moment, in which the window has a hole.
    if (theme.isClear)
    {
        GlassMaterial desktop = limit(palette.windowBackground, levels.window, theme.windowBlur);
        const float rest = static_cast<float>(1 - theme.openness);
        desktop.tint.alpha = static_cast<uint8_t>(std::lround(desktop.tint.alpha * rest));
        desktop.darkest *= rest;
        desktop.lightest = 1 - (1 - desktop.lightest) * rest;
        result.desktop = desktop;
    }
    result.colors.surface = frost(palette.surface, levels.surface);
    result.colors.surfaceHover = frost(palette.surfaceHover, levels.highlight);
    result.colors.selection =
        WithAlpha(theme.isFrosted ? palette.accent : palette.selection, levels.selection);
    result.colors.windowGlow = brighten(palette.windowGlow);
    result.colors.cornerGlow = brighten(palette.cornerGlow);
    result.colors.textSecondary =
        Blend(WithAlpha(palette.textPrimary, static_cast<uint8_t>(std::lround(levels.textEmphasis * 255))),
              palette.textSecondary);
    return result;
}

std::vector<ColorValue> TextBackgrounds(const WindowTheme& theme, const ThemedPalette& palette)
{
    const ColorPalette& colors = palette.colors;
    // Lets the strongest colors there are shine through.
    const auto addAll = [](std::vector<ColorValue>& visible, const GlassMaterial& glass) {
        for (int color = 0; color < 8; ++color)
        {
            const auto channel = [color](int bit) { return static_cast<uint8_t>(color & bit ? 255 : 0); };
            visible.push_back(SeeThrough(glass, {255, channel(1), channel(2), channel(4)}));
        }
    };
    std::vector<ColorValue> windows;
    if (palette.desktop)
    {
        addAll(windows, *palette.desktop);
    }
    else
    {
        windows.push_back(palette.window);
    }

    std::vector<ColorValue> behind;
    for (const ColorValue window : windows)
    {
        behind.push_back(window);
        behind.push_back(Blend(colors.windowGlow, window));
        if (theme.isClear)
        {
            behind.push_back(Blend(colors.cornerGlow, window));
        }
    }
    std::vector<ColorValue> panes;
    for (const ColorValue color : theme.isClear ? windows : behind)
    {
        const ColorValue pane = Blend(palette.pane, color);
        panes.push_back(pane);
        panes.push_back(Blend(colors.cornerGlow, pane));
        if (theme.isClear)
        {
            panes.push_back(Blend(colors.windowGlow, pane));
        }
    }

    std::vector<ColorValue> backgrounds = panes;
    for (const ColorValue pane : panes)
    {
        backgrounds.push_back(Blend(palette.card, pane));
        backgrounds.push_back(Blend(palette.dialog.tint, pane));
    }
    // The sidebar has no pane.
    backgrounds.insert(backgrounds.end(), behind.begin(), behind.end());
    addAll(backgrounds, palette.popupGlass);
    const size_t count = backgrounds.size();
    for (size_t index = 0; index < count; ++index)
    {
        for (const ColorValue top : {colors.surface, colors.surfaceHover, colors.selection})
        {
            backgrounds.push_back(Blend(top, backgrounds[index]));
        }
    }
    backgrounds.push_back(palette.popup);
    // Text fields in panels.
    backgrounds.push_back(Blend(palette.card, palette.popup));
    return backgrounds;
}

} // namespace slipway
