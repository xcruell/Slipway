#include "pch.h"
#include "Slipway/Controls/ChoiceButton.h"

#include "Slipway/Themes/ThemeResource.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;

Controls::RadioButton CreateChoiceButton(winrt::hstring const& name,
                                         winrt::Windows::Foundation::IInspectable const& content,
                                         bool isChosen, ErrorReporter& errors, std::function<void()> choose)
{
    Controls::RadioButton choice;
    choice.Style(ThemeResource<Style>(L"ChoiceStyle"));
    choice.Content(content);
    choice.IsChecked(isChosen);
    Automation::AutomationProperties::SetName(choice, name);
    // Connected last, so that showing the current choice does not count as choosing.
    choice.Checked(
        [&errors, name, choose = std::move(choose)](auto&&, auto&&) { errors.Guard(name, choose); });
    return choice;
}

} // namespace slipway
