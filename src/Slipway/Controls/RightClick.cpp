#include "pch.h"
#include "Slipway/Controls/RightClick.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;
using winrt::Microsoft::UI::Input::PointerDeviceType;
using winrt::Microsoft::UI::Input::PointerUpdateKind;
using winrt::Windows::Foundation::IInspectable;
using winrt::Windows::Foundation::Point;

namespace
{

constexpr const wchar_t* ErrorContext = L"Right mouse button";

struct RightButton
{
    bool isDown{};
    // WinUI may ask as well after the release.
    bool hasShown{};
};

} // namespace

void OnMenuRequested(UIElement const& element, ErrorReporter& errors,
                     std::function<void(IInspectable const&, std::optional<Point>)> show)
{
    const auto state = std::make_shared<RightButton>();
    // Entries mark these events as handled, but they are needed here as well.
    constexpr bool HandledToo = true;
    const auto onPointer = [&errors](auto action) {
        return winrt::box_value(Input::PointerEventHandler{
            [&errors, action](IInspectable const& sender, Input::PointerRoutedEventArgs const& args) {
                errors.Guard(ErrorContext,
                             [&] { action(args, args.GetCurrentPoint(sender.as<UIElement>())); });
            }});
    };
    element.AddHandler(UIElement::PointerPressedEvent(), onPointer([state](auto&&, auto const& point) {
                           // Fingers and pens forget the last click too, but WinUI decides about them.
                           *state = {.isDown = point.PointerDeviceType() == PointerDeviceType::Mouse &&
                                               point.Properties().PointerUpdateKind() ==
                                                   PointerUpdateKind::RightButtonPressed};
                       }),
                       HandledToo);
    element.AddHandler(UIElement::PointerReleasedEvent(),
                       onPointer([state, show](auto const& args, auto const& point) {
                           if (state->isDown && point.Properties().PointerUpdateKind() ==
                                                    PointerUpdateKind::RightButtonReleased)
                           {
                               *state = {.hasShown = true};
                               args.Handled(true);
                               show(args.OriginalSource(), point.Position());
                           }
                       }),
                       HandledToo);
    element.ContextRequested([&errors, state, show = std::move(show)](
                                 UIElement const& sender, Input::ContextRequestedEventArgs const& args) {
        errors.Guard(ErrorContext, [&] {
            args.Handled(true);
            Point position;
            const bool hasPosition = args.TryGetPosition(sender, position);
            if (hasPosition && std::exchange(state->hasShown, false))
            {
                return;
            }
            show(args.OriginalSource(), hasPosition ? std::optional{position} : std::nullopt);
        });
    });
}

} // namespace slipway
