#include "pch.h"
#include "Slipway/Controls/MiddleClick.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;

void OnMiddleClick(UIElement const& element, ErrorReporter& errors,
                   std::function<void(Input::PointerRoutedEventArgs const& args)> action)
{
    // Buttons and entries mark the event as handled, but it is needed here as well.
    constexpr bool HandledToo = true;
    element.AddHandler(
        UIElement::PointerPressedEvent(),
        winrt::box_value(Input::PointerEventHandler{
            [&errors, action = std::move(action)](winrt::Windows::Foundation::IInspectable const& sender,
                                                  Input::PointerRoutedEventArgs const& args) {
                errors.Guard(L"Middle mouse button", [&] {
                    if (args.GetCurrentPoint(sender.as<UIElement>()).Properties().IsMiddleButtonPressed())
                    {
                        args.Handled(true);
                        action(args);
                    }
                });
            }}),
        HandledToo);
}

} // namespace slipway
