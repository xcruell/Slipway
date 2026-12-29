#include "pch.h"
#include "Slipway/Controls/DraggableRows.h"

#include "Slipway/Controls/TileReordering.h"
#include "Slipway/Themes/ThemeResource.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;
using winrt::Microsoft::UI::Input::InputSystemCursor;
using winrt::Microsoft::UI::Input::InputSystemCursorShape;
using winrt::Windows::Foundation::IInspectable;

StackPanel CreateDraggableRow(FrameworkElement const& content)
{
    ContentControl handle;
    handle.Style(ThemeResource<Style>(L"DragHandleStyle"));
    handle.as<IUIElementProtected>().ProtectedCursor(
        InputSystemCursor::Create(InputSystemCursorShape::SizeNorthSouth));
    Grid::SetColumn(content, 1);
    Grid line;
    for (const auto& width :
         {GridLengthHelper::Auto(), GridLengthHelper::FromValueAndType(1, GridUnitType::Star)})
    {
        ColumnDefinition column;
        column.Width(width);
        line.ColumnDefinitions().Append(column);
    }
    line.Children().Append(handle);
    line.Children().Append(content);
    StackPanel row;
    row.Children().Append(line);
    return row;
}

void ShowDragHandle(StackPanel const& row, bool isVisible)
{
    row.Children().GetAt(0).as<Grid>().Children().GetAt(0).Visibility(isVisible ? Visibility::Visible
                                                                                : Visibility::Collapsed);
}

void AddDraggableRows(StackPanel const& card, const std::vector<StackPanel>& rows, ErrorReporter& errors,
                      RowsArranged finished, std::function<bool(UIElement const&)> isBlocked)
{
    const auto shown = winrt::single_threaded_observable_vector<IInspectable>();
    for (const StackPanel& row : rows)
    {
        row.Tag(winrt::box_value(shown.Size()));
        shown.Append(row);
    }
    ItemsRepeater list;
    list.ItemsSource(shown);
    const auto placeOf = [](IInspectable const& row) -> size_t {
        return winrt::unbox_value<uint32_t>(row.as<FrameworkElement>().Tag());
    };
    const auto moved = std::make_shared<size_t>();
    EnableTileReordering(
        list, errors,
        [shown, moved, placeOf](int32_t from, int32_t to) {
            const auto row = shown.GetAt(static_cast<uint32_t>(from));
            *moved = placeOf(row);
            shown.RemoveAt(static_cast<uint32_t>(from));
            shown.InsertAt(static_cast<uint32_t>(to), row);
        },
        [shown, moved, placeOf, finished = std::move(finished)] {
            std::vector<size_t> order;
            std::ranges::transform(shown, std::back_inserter(order), placeOf);
            finished(order, *moved);
        },
        std::move(isBlocked));
    card.Children().Append(list);
}

} // namespace slipway
