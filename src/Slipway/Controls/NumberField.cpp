#include "pch.h"
#include "Slipway/Controls/NumberField.h"

#include "Slipway/Controls/StyledElements.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;
using winrt::Windows::System::VirtualKey;

namespace
{

constexpr const wchar_t* ErrorContext = L"Number field";

void Step(TextBox const& field, int steps, NumberRange range)
{
    field.Text(winrt::to_hstring(StepNumber(field.Text(), steps, range)));
    field.SelectionStart(static_cast<int32_t>(field.Text().size()));
}

} // namespace

TextBox AddNumberField(Panel const& panel, const wchar_t* name, int number, NumberRange range,
                       ErrorReporter& errors)
{
    const TextBox field = AddField(panel, name, std::to_wstring(number));
    field.MaxLength(static_cast<int32_t>(std::to_wstring(range.most).size()));
    Input::InputScope digits;
    digits.Names().Append(Input::InputScopeName{Input::InputScopeNameValue::Number});
    field.InputScope(digits);
    field.BeforeTextChanging([](auto&&, TextBoxBeforeTextChangingEventArgs const& args) {
        args.Cancel(std::ranges::any_of(args.NewText(),
                                        [](wchar_t letter) { return letter < L'0' || letter > L'9'; }));
    });
    field.PreviewKeyDown([range, &errors](winrt::Windows::Foundation::IInspectable const& sender,
                                          Input::KeyRoutedEventArgs const& args) {
        const int steps = args.Key() == VirtualKey::Up ? 1 : args.Key() == VirtualKey::Down ? -1 : 0;
        if (steps != 0)
        {
            args.Handled(true);
            errors.Guard(ErrorContext, [&] { Step(sender.as<TextBox>(), steps, range); });
        }
    });
    // Touchpads send parts of a notch. They are collected until there is a whole one.
    const auto turned = std::make_shared<int>();
    const Input::PointerEventHandler onWheel{
        [range, turned, &errors](winrt::Windows::Foundation::IInspectable const& sender,
                                 Input::PointerRoutedEventArgs const& args) {
            const auto self = sender.as<TextBox>();
            const auto properties = args.GetCurrentPoint(self).Properties();
            // Without the focus, the page has to scroll as usual, and no number may change by accident.
            if (self.FocusState() == FocusState::Unfocused || properties.IsHorizontalMouseWheel())
            {
                return;
            }
            args.Handled(true);
            *turned += properties.MouseWheelDelta();
            const int steps = *turned / WHEEL_DELTA;
            *turned %= WHEEL_DELTA;
            if (steps != 0)
            {
                errors.Guard(ErrorContext, [&] { Step(self, steps, range); });
            }
        }};
    // The field itself may have handled the event already.
    field.AddHandler(UIElement::PointerWheelChangedEvent(), winrt::box_value(onWheel), true);
    return field;
}

} // namespace slipway
