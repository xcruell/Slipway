#include "pch.h"
#include "Slipway/Controls/PanelFlyout.h"

#include "Slipway/Controls/StyledElements.h"
#include "Slipway/Themes/ThemeResource.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;

Flyout CreatePanelFlyout(FillPanel fill, const wchar_t* errorContext, ErrorReporter& errors)
{
    Flyout flyout;
    flyout.FlyoutPresenterStyle(ThemeResource<Style>(L"PanelFlyoutStyle"));
    flyout.Placement(Primitives::FlyoutPlacementMode::Top);
    flyout.Opening([fill = std::move(fill), errorContext,
                    &errors](winrt::Windows::Foundation::IInspectable const& sender, auto&&) {
        errors.Guard(errorContext, [&] { fill(sender.as<Flyout>()); });
    });
    return flyout;
}

Button CreatePanelButton(const wchar_t* name, IconProvider::ImageSource const& icon, const wchar_t* style,
                         Flyout const& panel)
{
    Button button;
    button.Style(ThemeResource<Style>(style));
    button.Content(CreateIcon(icon, L"ToolbarIconSize"));
    Automation::AutomationProperties::SetName(button, name);
    ToolTipService::SetToolTip(button, winrt::box_value(winrt::hstring{name}));
    button.Flyout(panel);
    return button;
}

} // namespace slipway
