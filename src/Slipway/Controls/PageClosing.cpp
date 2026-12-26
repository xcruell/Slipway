#include "pch.h"
#include "Slipway/Controls/PageClosing.h"

#include "Slipway.Core/Language/Language.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;

void EnablePageClosing(UIElement const& page, Controls::Button const& button, ErrorReporter& errors,
                       std::function<void()> close)
{
    constexpr const wchar_t* ErrorContext = L"Close page";
    const winrt::hstring name{CurrentTexts().close()};
    Automation::AutomationProperties::SetName(button, name);
    Controls::ToolTipService::SetToolTip(button, winrt::box_value(name));
    button.Click([close, &errors](auto&&, auto&&) { errors.Guard(ErrorContext, close); });
    page.KeyDown([close = std::move(close), &errors](auto&&, Input::KeyRoutedEventArgs const& args) {
        errors.Guard(ErrorContext, [&] {
            if (args.Key() == winrt::Windows::System::VirtualKey::Escape)
            {
                args.Handled(true);
                close();
            }
        });
    });
}

} // namespace slipway
