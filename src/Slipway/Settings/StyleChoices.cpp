#include "pch.h"
#include "Slipway/Settings/StyleChoices.h"

#include "Slipway.Core/Language/Language.h"
#include "Slipway/Controls/ChoiceButton.h"
#include "Slipway/Themes/ThemeResource.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;
using namespace winrt::Microsoft::UI::Xaml::Media;

namespace
{

// A circle with the two colors of the style, and its name below.
UIElement CreateSwatch(const ColorStyle& style, winrt::hstring const& styleName)
{
    const auto addStop = [](GradientBrush const& brush, ColorValue color, double offset) {
        GradientStop stop;
        stop.Color({255, color.red, color.green, color.blue});
        stop.Offset(offset);
        brush.GradientStops().Append(stop);
    };
    LinearGradientBrush fill;
    fill.StartPoint({0, 0});
    fill.EndPoint({1, 1});
    addStop(fill, style.dark.accent, 0.35);
    addStop(fill, style.dark.cornerGlow, 1);

    const double size = ThemeResource<double>(L"SwatchSize");
    Shapes::Ellipse circle;
    circle.Width(size);
    circle.Height(size);
    circle.Fill(fill);

    TextBlock name;
    name.Text(styleName);
    name.HorizontalAlignment(HorizontalAlignment::Center);

    StackPanel swatch;
    swatch.Spacing(ThemeResource<double>(L"SwatchSpacing"));
    swatch.Children().Append(circle);
    swatch.Children().Append(name);
    return swatch;
}

} // namespace

void AddStyleChoices(Panel const& panel, ThemeService& themes, ErrorReporter& errors,
                     std::function<void()> changed)
{
    const auto add = [&](const ColorStyle& style, winrt::hstring const& name) {
        panel.Children().Append(CreateChoiceButton(name, CreateSwatch(style, name), &style == &themes.Style(),
                                                   errors, [&themes, changed, &style] {
                                                       themes.Choose(style);
                                                       changed();
                                                   }));
    };
    for (const ColorStyle& style : ColorStyles())
    {
        add(style, winrt::hstring{style.name});
    }
    add(themes.CustomStyle(), CurrentTexts().customStyle());
}

void AddModeChoices(Panel const& panel, ThemeService& themes, ErrorReporter& errors,
                    std::function<void()> changed)
{
    const Texts& texts = CurrentTexts();
    for (const auto& [appearance, name] :
         {std::pair{Appearance::System, L"Windows"}, std::pair{Appearance::Light, texts.light()},
          std::pair{Appearance::Dark, texts.dark()}})
    {
        panel.Children().Append(CreateChoiceButton(name, winrt::box_value(name),
                                                   appearance == themes.CurrentAppearance(), errors,
                                                   [&themes, changed, appearance] {
                                                       themes.Choose(appearance);
                                                       changed();
                                                   }));
    }
}

} // namespace slipway
