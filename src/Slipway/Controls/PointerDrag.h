#pragma once

#include "Slipway/Composition/ErrorReporter.h"

namespace slipway
{

// What happens while something is dragged. area is the element that EnablePointerDrag got.
struct PointerDrag
{
    using Area = winrt::Microsoft::UI::Xaml::UIElement;
    using Position = winrt::Windows::Foundation::Point;

    // Whether something at this position can be dragged. source is the innermost element there.
    std::function<bool(Area const& area, Position position,
                       winrt::Microsoft::UI::Xaml::DependencyObject const& source)>
        press;
    // The pointer has moved far enough. False if there is nothing to drag any more.
    std::function<bool(Area const& area)> begin;
    std::function<void(Area const& area, Position position)> move;
    // Runs once for every successful begin.
    std::function<void(Area const& area)> end;
};

// Reports dragging with the left mouse button, a finger or a pen. Buttons inside of area still work, but a
// drag no longer counts as a click.
void EnablePointerDrag(winrt::Microsoft::UI::Xaml::UIElement const& area, ErrorReporter& errors,
                       const wchar_t* errorContext, PointerDrag drag);

} // namespace slipway
