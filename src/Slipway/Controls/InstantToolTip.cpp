#include "pch.h"
#include "Slipway/Controls/InstantToolTip.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;
using Input::PointerEventHandler;

void ShowInstantly(Controls::ToolTip const& toolTip, UIElement const& owner, ErrorReporter& errors)
{
    // Weak, because owner keeps both the tooltip and the handlers.
    const auto open = [weakToolTip = winrt::make_weak(toolTip), &errors](bool isOpen) {
        return [weakToolTip, &errors, isOpen](auto&&, auto&&) {
            errors.Guard(L"Tooltip", [&] {
                if (const auto target = weakToolTip.get())
                {
                    target.IsOpen(isOpen);
                }
            });
        };
    };
    owner.PointerEntered(open(true));
    owner.PointerExited(open(false));
    owner.PointerCanceled(open(false));
    // Must not cover a menu or a tile that is being moved. Buttons handle the event themselves.
    owner.AddHandler(UIElement::PointerPressedEvent(), winrt::box_value(PointerEventHandler{open(false)}),
                     true);
    owner.as<FrameworkElement>().Unloaded(open(false));
}

} // namespace slipway
