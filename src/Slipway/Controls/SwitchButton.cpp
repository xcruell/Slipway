#include "pch.h"
#include "Slipway/Controls/SwitchButton.h"

#include "Slipway/Themes/ThemeResource.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;
using Controls::Primitives::ToggleButton;

ToggleButton CreateSwitchButton(winrt::hstring const& name, bool isOn, ErrorReporter& errors,
                                std::function<void(bool isOn)> change)
{
    ToggleButton button;
    button.Style(ThemeResource<Style>(L"SwitchStyle"));
    button.Content(winrt::box_value(name));
    button.IsChecked(isOn);
    button.Click([&errors, name, change = std::move(change)](
                     winrt::Windows::Foundation::IInspectable const& sender, auto&&) {
        errors.Guard(name, [&] { change(sender.as<ToggleButton>().IsChecked().Value()); });
    });
    return button;
}

} // namespace slipway
