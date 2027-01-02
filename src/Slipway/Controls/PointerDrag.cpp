#include "pch.h"
#include "Slipway/Controls/PointerDrag.h"

#include "Slipway/Controls/RepeaterElements.h"
#include "Slipway/Themes/ThemeResource.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;
using winrt::Windows::Foundation::IInspectable;
using winrt::Windows::Foundation::Point;

namespace
{

// The state of one area, shared by its event handlers.
struct DragState
{
    PointerDrag drag;
    // The element under the pressed mouse button.
    winrt::weak_ref<DependencyObject> source;
    Point start{};
    bool isPressed{};
    bool isDragging{};
};

// Returns whether something is being dragged.
bool Move(DragState& state, UIElement const& area, Point position, Input::Pointer const& pointer)
{
    if (!state.isPressed)
    {
        return false;
    }
    if (!state.isDragging)
    {
        const float distance = std::hypot(position.X - state.start.X, position.Y - state.start.Y);
        if (distance < static_cast<float>(ThemeResource<double>(L"DragThreshold")))
        {
            return false;
        }
        if (!state.drag.begin(area))
        {
            state.isPressed = false;
            return false;
        }
        TakePointer(area, state.source.get(), pointer);
        state.isDragging = true;
    }
    state.drag.move(area, position);
    return true;
}

void End(DragState& state, UIElement const& area)
{
    state.isPressed = false;
    if (std::exchange(state.isDragging, false))
    {
        state.drag.end(area);
    }
}

} // namespace

void EnablePointerDrag(UIElement const& area, ErrorReporter& errors, const wchar_t* errorContext,
                       PointerDrag drag)
{
    const auto shared = std::make_shared<DragState>();
    shared->drag = std::move(drag);
    const auto onPointer = [&errors, errorContext, shared](auto action) {
        return winrt::box_value(Input::PointerEventHandler{
            [&errors, errorContext, shared, action](IInspectable const& sender,
                                                    Input::PointerRoutedEventArgs const& args) {
                errors.Guard(errorContext, [&] { action(*shared, sender.as<UIElement>(), args); });
            }});
    };
    // Buttons mark these events as handled, but they are needed here as well.
    constexpr bool HandledToo = true;
    area.AddHandler(UIElement::PointerPressedEvent(),
                    onPointer([](DragState& state, UIElement const& view, auto const& args) {
                        const auto point = args.GetCurrentPoint(view);
                        const auto source = args.OriginalSource().template try_as<DependencyObject>();
                        if (point.Properties().IsLeftButtonPressed())
                        {
                            state.source = source;
                            state.start = point.Position();
                            state.isDragging = false;
                            state.isPressed = state.drag.press(view, state.start, source);
                        }
                    }),
                    HandledToo);
    area.AddHandler(UIElement::PointerMovedEvent(),
                    onPointer([](DragState& state, UIElement const& view, auto const& args) {
                        if (Move(state, view, args.GetCurrentPoint(view).Position(), args.Pointer()))
                        {
                            args.Handled(true);
                        }
                    }),
                    HandledToo);
    area.AddHandler(UIElement::PointerReleasedEvent(),
                    onPointer([](DragState& state, UIElement const& view, auto const& args) {
                        const bool wasDragging = state.isDragging;
                        End(state, view);
                        // Others may be using the same movement for something else, and would lose the mouse.
                        if (wasDragging)
                        {
                            view.ReleasePointerCapture(args.Pointer());
                        }
                    }),
                    HandledToo);
    // Also raised for the button when the drag begins. Only the loss of the own capture ends it.
    area.AddHandler(UIElement::PointerCaptureLostEvent(),
                    onPointer([](DragState& state, UIElement const& view, auto const& args) {
                        if (args.OriginalSource() == view)
                        {
                            End(state, view);
                        }
                    }),
                    HandledToo);
}

} // namespace slipway
