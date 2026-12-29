#pragma once

#include "Slipway/Composition/UserSettings.h"
#include "Slipway/Themes/DesktopGlass.h"
#include "Slipway.Core/Themes/WindowThemes.h"

namespace slipway
{

// The only place that changes colors. Knows the chosen color style and whether the program is light or dark,
// and remembers both in the settings. Use it only on the UI thread.
class ThemeService
{
public:
    explicit ThemeService(UserSettings& settings, ErrorReporter& errors);
    ThemeService(const ThemeService&) = delete;
    ThemeService& operator=(const ThemeService&) = delete;

    // Makes the content of a window follow the chosen appearance. Colors reach it without this.
    // backLayers are the parts of it that lie behind the lights if the theme is clear, the last one in front.
    // glass is the one of the window. A window that was connected before is no longer updated.
    void Connect(winrt::Microsoft::UI::Xaml::FrameworkElement const& windowContent,
                 std::vector<winrt::Microsoft::UI::Xaml::UIElement> backLayers,
                 winrt::com_ptr<DesktopGlass> glass);

    // One of WindowThemes().
    [[nodiscard]] const WindowTheme& Theme() const noexcept;
    void Choose(const WindowTheme& theme);
    // The theme with the glass that the user wants.
    [[nodiscard]] WindowTheme AdjustedTheme() const noexcept;
    [[nodiscard]] GlassLook Glass() const noexcept;
    // Empty: the standard.
    void GlassClarity(std::optional<double> clarity);
    void GlassBlur(std::optional<double> blur);

    [[nodiscard]] const ColorStyle& Style() const noexcept;
    [[nodiscard]] Appearance CurrentAppearance() const noexcept;
    // style is one of ColorStyles(), or CustomStyle().
    void Choose(const ColorStyle& style);
    void Choose(Appearance appearance);

    // Whether every start takes another color style. Light or dark stays as it is.
    [[nodiscard]] bool IsStyleRandom() const noexcept;
    void IsStyleRandom(bool isRandom);

    // The colors that the user has picked, separately for dark and light.
    [[nodiscard]] const ColorStyle& CustomStyle() const noexcept;
    [[nodiscard]] CustomColors PickedColors(bool isDark) const noexcept;
    void PickColors(bool isDark, const CustomColors& colors);

private:
    void ComposeCustomStyle();
    void ChooseRandomStyle();
    void ApplyStyle();
    // Lets the colors of the window change softly into those of the current style.
    void FadeToStyle();
    void ContinueFade();
    void Fill(const ColorPalette& dark, const ColorPalette& light) const;
    void ApplyAppearance() const;
    void ArrangeLayers() const;
    void ShowDesktop() const;

    UserSettings& m_settings;
    ErrorReporter& m_errors;
    ColorStyle m_customStyle;
    // Points to m_customStyle or to one of ColorStyles().
    const ColorStyle* m_style;
    // One of WindowThemes().
    const WindowTheme* m_theme;
    winrt::weak_ref<winrt::Microsoft::UI::Xaml::FrameworkElement> m_windowContent;
    std::vector<winrt::weak_ref<winrt::Microsoft::UI::Xaml::UIElement>> m_backLayers;
    winrt::com_ptr<DesktopGlass> m_glass;
    // The colors that are visible at the moment, and those from which the current change has started.
    ColorPalette m_shownDark;
    ColorPalette m_shownLight;
    ColorPalette m_fadeFromDark;
    ColorPalette m_fadeFromLight;
    std::chrono::steady_clock::time_point m_fadeStart;
    // Runs while the colors change.
    winrt::Microsoft::UI::Xaml::Media::CompositionTarget::Rendering_revoker m_fading;
};

} // namespace slipway
