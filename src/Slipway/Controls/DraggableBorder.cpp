#include "pch.h"
#include "Slipway/Controls/DraggableBorder.h"

#include "Slipway/Themes/ThemeResource.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;
using winrt::Microsoft::UI::Input::InputSystemCursor;
using winrt::Microsoft::UI::Input::InputSystemCursorShape;

namespace
{

constexpr const wchar_t* ErrorContext = L"Border";

} // namespace

Primitives::Thumb CreateDraggableBorder(std::wstring_view name, ErrorReporter& errors,
                                        std::function<void(double distance)> drag,
                                        std::function<void()> reset)
{
    Primitives::Thumb border;
    border.Style(ThemeResource<Style>(L"PaneBorderStyle"));
    Automation::AutomationProperties::SetName(border, name);
    // The cursor is a protected property, which only derived classes should set. WinUI offers no other way.
    border.as<IUIElementProtected>().ProtectedCursor(
        InputSystemCursor::Create(InputSystemCursorShape::SizeWestEast));
    border.DragDelta([&errors, drag = std::move(drag)](auto&&, Primitives::DragDeltaEventArgs const& args) {
        errors.Guard(ErrorContext, [&] { drag(args.HorizontalChange()); });
    });
    border.DoubleTapped(
        [&errors, reset = std::move(reset)](auto&&, auto&&) { errors.Guard(ErrorContext, reset); });
    return border;
}

} // namespace slipway
