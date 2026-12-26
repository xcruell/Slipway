#include "pch.h"
#include "Slipway/Controls/RepeaterElements.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;
using winrt::Microsoft::UI::Xaml::Controls::ItemsRepeater;
using winrt::Microsoft::UI::Xaml::Controls::ItemsView;

UIElement FindElementOf(ItemsRepeater const& repeater, winrt::Windows::Foundation::IInspectable const& source)
{
    for (auto current = source.try_as<DependencyObject>(); current;)
    {
        const auto parent = Media::VisualTreeHelper::GetParent(current);
        if (parent == repeater)
        {
            return current.as<UIElement>();
        }
        current = parent;
    }
    return nullptr;
}

int32_t FindIndexAt(ItemsRepeater const& repeater, winrt::Windows::Foundation::Point position)
{
    for (int32_t index = 0; index < repeater.ItemsSourceView().Count(); ++index)
    {
        // Entries outside of the visible area have no element.
        if (const auto element = repeater.TryGetElement(index))
        {
            const auto size = element.ActualSize();
            const auto bounds = element.TransformToVisual(repeater).TransformBounds({0, 0, size.x, size.y});
            if (position.X >= bounds.X && position.X < bounds.X + bounds.Width && position.Y >= bounds.Y &&
                position.Y < bounds.Y + bounds.Height)
            {
                return index;
            }
        }
    }
    return -1;
}

void TakePointer(ItemsRepeater const& repeater, winrt::Windows::Foundation::IInspectable const& source,
                 Input::Pointer const& pointer)
{
    for (auto current = source.try_as<DependencyObject>(); current && current != repeater;
         current = Media::VisualTreeHelper::GetParent(current))
    {
        if (const auto element = current.try_as<UIElement>())
        {
            element.ReleasePointerCaptures();
        }
    }
    repeater.CapturePointer(pointer);
}

UIElement BringIntoView(ItemsView const& list, int32_t index, BringIntoViewOptions const& options)
{
    list.UpdateLayout();
    const auto repeater = list.ScrollView().Content().as<ItemsRepeater>();
    const auto items = repeater.ItemsSourceView();
    if (!items || index < 0 || index >= items.Count())
    {
        return nullptr;
    }
    const auto element = repeater.GetOrCreateElement(index);
    // Only this gives a new element its place.
    list.UpdateLayout();
    element.StartBringIntoView(options);
    return element;
}

void SelectOnly(ItemsView const& list, int32_t index)
{
    list.DeselectAll();
    list.Select(index);
}

} // namespace slipway
