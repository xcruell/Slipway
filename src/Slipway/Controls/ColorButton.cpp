#include "pch.h"
#include "Slipway/Controls/ColorButton.h"

#include "Slipway/Themes/ThemeResource.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;

ColorFlyout::ColorFlyout(ErrorReporter& errors, std::function<void(uint32_t)> pick)
{
    m_picker.IsMoreButtonVisible(false);
    m_picker.IsColorChannelTextInputVisible(false);
    m_picker.ColorChanged([&errors, isShowing = m_isShowing,
                           pick = std::move(pick)](auto&&, ColorChangedEventArgs const& args) {
        errors.Guard(L"Colors", [&] {
            if (!*isShowing)
            {
                const auto color = args.NewColor();
                pick(static_cast<uint32_t>(color.R << 16 | color.G << 8 | color.B));
            }
        });
    });
    m_flyout.FlyoutPresenterStyle(ThemeResource<Style>(L"PanelFlyoutStyle"));
    m_flyout.Content(m_picker);
}

Flyout ColorFlyout::Element() const
{
    return m_flyout;
}

void ColorFlyout::Show(uint32_t color) const
{
    *m_isShowing = true;
    const auto finish = wil::scope_exit([&] { *m_isShowing = false; });
    if (m_picker.Color() != ToColor(color))
    {
        m_picker.Color(ToColor(color));
    }
}

ColorButton::ColorButton(const wchar_t* name, ErrorReporter& errors, std::function<void(uint32_t)> pick)
    : m_flyout{errors, std::move(pick)}
{
    Shapes::Ellipse dot;
    dot.Style(ThemeResource<Style>(L"ColorDotStyle"));
    dot.Fill(m_fill);
    TextBlock label;
    label.Text(name);
    label.VerticalAlignment(VerticalAlignment::Center);
    StackPanel content;
    content.Orientation(Orientation::Horizontal);
    content.Spacing(ThemeResource<double>(L"ToolbarTextSpacing"));
    content.Children().Append(dot);
    content.Children().Append(label);

    m_button.Style(ThemeResource<Style>(L"ColorButtonStyle"));
    m_button.Content(content);
    m_button.Flyout(m_flyout.Element());
    Automation::AutomationProperties::SetName(m_button, name);
}

Button ColorButton::Element() const
{
    return m_button;
}

void ColorButton::Show(uint32_t color) const
{
    m_fill.Color(ToColor(color));
    m_flyout.Show(color);
}

winrt::Windows::UI::Color ToColor(uint32_t rgb)
{
    return {255, static_cast<uint8_t>(rgb >> 16), static_cast<uint8_t>(rgb >> 8), static_cast<uint8_t>(rgb)};
}

} // namespace slipway
