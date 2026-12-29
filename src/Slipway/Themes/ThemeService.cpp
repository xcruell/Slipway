#include "pch.h"
#include "Slipway/Themes/ThemeService.h"

#include "Slipway/Controls/Motion.h"
#include "Slipway/Themes/GlassBrush.h"

namespace slipway
{

namespace
{

using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Media;

constexpr std::chrono::milliseconds ColorFadeTime{250};

struct SolidColor
{
    const wchar_t* brush;
    ColorValue ColorPalette::* value;
};

constexpr SolidColor SolidColors[]{
    {L"WindowBackground", &ColorPalette::windowBackground},
    {L"Surface", &ColorPalette::surface},
    {L"SurfaceHover", &ColorPalette::surfaceHover},
    {L"TextPrimary", &ColorPalette::textPrimary},
    {L"TextSecondary", &ColorPalette::textSecondary},
    {L"Selection", &ColorPalette::selection},
    {L"Track", &ColorPalette::track},
    {L"PreviewPlate", &ColorPalette::previewPlate},
    {L"Accent", &ColorPalette::accent},
    {L"Danger", &ColorPalette::danger},
    {L"OnDanger", &ColorPalette::onDanger},
};

winrt::Windows::UI::Color ToColor(ColorValue value)
{
    return {value.alpha, value.red, value.green, value.blue};
}

template <typename Brush> Brush FindBrush(ResourceDictionary const& colors, const wchar_t* name)
{
    return colors.Lookup(winrt::box_value(name)).as<Brush>();
}

void SetGlow(ResourceDictionary const& colors, const wchar_t* name, ColorValue value)
{
    // New stops instead of new colors: RadialGradientBrush does not notice changes inside a stop.
    const auto brush = FindBrush<RadialGradientBrush>(colors, name);
    const auto stops = brush.GradientStops();
    stops.Clear();
    const auto addStop = [&](ColorValue color, double offset) {
        GradientStop stop;
        stop.Color(ToColor(color));
        stop.Offset(offset);
        stops.Append(stop);
    };
    // Fades out along a wave. With only two stops, the middle and the edge would be visible as soon as
    // nothing blurs the light. The color stays the same, so that it does not turn gray on its way out.
    constexpr int Steps = 16;
    // Of the brush: the few levels of a weak color would be too coarse for a smooth curve.
    brush.Opacity(value.alpha / 255.0);
    for (int step = 0; step <= Steps; ++step)
    {
        const double offset = static_cast<double>(step) / Steps;
        value.alpha = static_cast<uint8_t>(std::lround(255 * (1 + std::cos(offset * std::numbers::pi)) / 2));
        addStop(value, offset);
    }
}

void SetGlass(ResourceDictionary const& colors, const wchar_t* name, const GlassMaterial& glass)
{
    const auto brush = FindBrush<winrt::Slipway::GlassBrush>(colors, name);
    winrt::get_self<winrt::Slipway::implementation::GlassBrush>(brush)->Show(glass);
}

void FillDictionary(ResourceDictionary const& colors, const ThemedPalette& themed)
{
    SetGlass(colors, L"DialogBackground", themed.dialog);
    SetGlass(colors, L"PopupGlass", themed.popupGlass);
    for (const auto& [brush, color] : {std::pair{L"Window", themed.window}, std::pair{L"Pane", themed.pane},
                                       std::pair{L"Card", themed.card}, std::pair{L"Popup", themed.popup}})
    {
        FindBrush<SolidColorBrush>(colors, brush).Color(ToColor(color));
    }
    const ColorPalette& palette = themed.colors;
    for (const auto& [brush, value] : SolidColors)
    {
        FindBrush<SolidColorBrush>(colors, brush).Color(ToColor(palette.*value));
    }
    SetGlow(colors, L"WindowGlow", palette.windowGlow);
    SetGlow(colors, L"CornerGlow", palette.cornerGlow);
}

// Colors.xaml is merged into several dictionaries, and each of them has its own brushes.
void FillEverywhere(ResourceDictionary const& resources, const ThemedPalette& darkColors,
                    const ThemedPalette& lightColors)
{
    const auto variants = resources.ThemeDictionaries();
    // "Default" is dark. "HighContrast" belongs to Windows and stays untouched.
    if (const auto dark = variants.TryLookup(winrt::box_value(L"Default")).try_as<ResourceDictionary>();
        dark && dark.HasKey(winrt::box_value(L"WindowGlow")))
    {
        FillDictionary(dark, darkColors);
        FillDictionary(variants.Lookup(winrt::box_value(L"Light")).as<ResourceDictionary>(), lightColors);
    }
    for (const ResourceDictionary& merged : resources.MergedDictionaries())
    {
        FillEverywhere(merged, darkColors, lightColors);
    }
}

ElementTheme ToElementTheme(Appearance appearance)
{
    switch (appearance)
    {
    case Appearance::System:
        return ElementTheme::Default;
    case Appearance::Light:
        return ElementTheme::Light;
    case Appearance::Dark:
        return ElementTheme::Dark;
    }
    FAIL_FAST();
}

} // namespace

ThemeService::ThemeService(UserSettings& settings, ErrorReporter& errors)
    : m_settings{settings}, m_errors{errors}, m_style{&ColorStyles().front()},
      m_theme{&WindowThemes().front()}
{
    ComposeCustomStyle();
    for (const WindowTheme& theme : WindowThemes())
    {
        if (theme.id == m_settings.Current().theme)
        {
            m_theme = &theme;
        }
    }
    for (const ColorStyle& style : ColorStyles())
    {
        if (style.id == m_settings.Current().colorStyle)
        {
            m_style = &style;
        }
    }
    if (m_customStyle.id == m_settings.Current().colorStyle)
    {
        m_style = &m_customStyle;
    }
    if (IsStyleRandom())
    {
        ChooseRandomStyle();
    }
    ApplyStyle();
}

void ThemeService::Connect(FrameworkElement const& windowContent, std::vector<UIElement> backLayers,
                           winrt::com_ptr<DesktopGlass> glass)
{
    m_windowContent = windowContent;
    m_backLayers.assign(backLayers.begin(), backLayers.end());
    m_glass = std::move(glass);
    windowContent.ActualThemeChanged(
        [this](auto&&, auto&&) { m_errors.Guard(L"Theme", [&] { ShowDesktop(); }); });
    ApplyAppearance();
    ArrangeLayers();
    ShowDesktop();
}

const WindowTheme& ThemeService::Theme() const noexcept
{
    return *m_theme;
}

void ThemeService::Choose(const WindowTheme& theme)
{
    m_theme = &theme;
    m_settings.Change([&theme](Settings& settings) { settings.theme = theme.id; });
    ApplyStyle();
    ArrangeLayers();
}

WindowTheme ThemeService::AdjustedTheme() const noexcept
{
    return Adjust(*m_theme, Glass());
}

GlassLook ThemeService::Glass() const noexcept
{
    // The file may contain any number.
    const Settings& settings = m_settings.Current();
    const GlassLook& standard = settings.standard.glass;
    return {.clarity = std::clamp(settings.glassClarity.value_or(standard.clarity), GlassLook::LowestClarity,
                                  GlassLook::HighestClarity),
            .blur = std::clamp(settings.glassBlur.value_or(standard.blur), GlassLook::LowestBlur,
                               GlassLook::HighestBlur)};
}

void ThemeService::GlassClarity(std::optional<double> clarity)
{
    m_settings.Change([clarity](Settings& settings) { settings.glassClarity = clarity; });
    ApplyStyle();
}

void ThemeService::GlassBlur(std::optional<double> blur)
{
    m_settings.Change([blur](Settings& settings) { settings.glassBlur = blur; });
    ApplyStyle();
}

void ThemeService::ShowDesktop() const
{
    if (!m_glass)
    {
        return;
    }
    if (const auto element = m_windowContent.get())
    {
        const bool isDark = element.ActualTheme() == ElementTheme::Dark;
        const ColorPalette& colors = isDark ? m_style->dark : m_style->light;
        m_glass->Show(ApplyTheme(AdjustedTheme(), colors, isDark).desktop);
    }
}

void ThemeService::ArrangeLayers() const
{
    const int count = static_cast<int>(m_backLayers.size());
    for (int index = 0; index < count; ++index)
    {
        if (const auto layer = m_backLayers[index].get())
        {
            // Everything else in the window has 0.
            Controls::Canvas::SetZIndex(layer, m_theme->isClear ? index - count : 0);
        }
    }
}

const ColorStyle& ThemeService::Style() const noexcept
{
    return *m_style;
}

Appearance ThemeService::CurrentAppearance() const noexcept
{
    return m_settings.Current().appearance;
}

void ThemeService::Choose(const ColorStyle& style)
{
    m_style = &style;
    m_settings.Change([&style](Settings& settings) { settings.colorStyle = style.id; });
    FadeToStyle();
}

void ThemeService::Choose(Appearance appearance)
{
    m_settings.Change([appearance](Settings& settings) { settings.appearance = appearance; });
    ApplyAppearance();
}

bool ThemeService::IsStyleRandom() const noexcept
{
    return m_settings.Current().usesRandomColorStyle;
}

void ThemeService::IsStyleRandom(bool isRandom)
{
    m_settings.Change([isRandom](Settings& settings) { settings.usesRandomColorStyle = isRandom; });
}

void ThemeService::ChooseRandomStyle()
{
    std::vector<const ColorStyle*> others;
    for (const ColorStyle& style : ColorStyles())
    {
        // The same style twice in a row would look as if nothing had happened.
        if (&style != m_style)
        {
            others.push_back(&style);
        }
    }
    std::random_device random;
    m_style = others.at(std::uniform_int_distribution<size_t>{0, others.size() - 1}(random));
    m_settings.Change([this](Settings& settings) { settings.colorStyle = m_style->id; });
}

const ColorStyle& ThemeService::CustomStyle() const noexcept
{
    return m_customStyle;
}

CustomColors ThemeService::PickedColors(bool isDark) const noexcept
{
    const Settings& settings = m_settings.Current();
    return (isDark ? settings.customDarkColors : settings.customLightColors)
        .value_or(StandardCustomColors(isDark));
}

void ThemeService::PickColors(bool isDark, const CustomColors& colors)
{
    m_settings.Change([&](Settings& settings) {
        (isDark ? settings.customDarkColors : settings.customLightColors) = colors;
    });
    ComposeCustomStyle();
    ApplyStyle();
}

void ThemeService::ComposeCustomStyle()
{
    m_customStyle = {.id = L"custom",
                     .name = L"Custom",
                     .dark = CreatePalette(PickedColors(true)),
                     .light = CreatePalette(PickedColors(false))};
}

void ThemeService::ApplyStyle()
{
    m_fading.revoke();
    m_shownDark = m_style->dark;
    m_shownLight = m_style->light;
    Fill(m_shownDark, m_shownLight);
    ShowDesktop();
}

void ThemeService::FadeToStyle()
{
    if (!m_windowContent.get() || !AnimationsEnabled())
    {
        ApplyStyle();
        return;
    }
    m_fadeFromDark = m_shownDark;
    m_fadeFromLight = m_shownLight;
    m_fadeStart = std::chrono::steady_clock::now();
    m_fading = CompositionTarget::Rendering(
        winrt::auto_revoke, [this](auto&&, auto&&) { m_errors.Guard(L"Theme", [&] { ContinueFade(); }); });
}

void ThemeService::ContinueFade()
{
    const double time =
        std::chrono::duration<double>(std::chrono::steady_clock::now() - m_fadeStart) / ColorFadeTime;
    if (time >= 1)
    {
        ApplyStyle();
        return;
    }
    // Starts and ends softly.
    const double share = time * time * (3 - 2 * time);
    m_shownDark = Between(m_fadeFromDark, m_style->dark, share);
    m_shownLight = Between(m_fadeFromLight, m_style->light, share);
    Fill(m_shownDark, m_shownLight);
}

void ThemeService::Fill(const ColorPalette& dark, const ColorPalette& light) const
{
    const WindowTheme theme = AdjustedTheme();
    FillEverywhere(Application::Current().Resources(), ApplyTheme(theme, dark, true),
                   ApplyTheme(theme, light, false));
}

void ThemeService::ApplyAppearance() const
{
    if (const auto element = m_windowContent.get())
    {
        element.RequestedTheme(ToElementTheme(CurrentAppearance()));
    }
}

} // namespace slipway
