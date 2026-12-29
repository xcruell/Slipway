#pragma once

#include "Slipway/Composition/ErrorReporter.h"

namespace slipway
{

// A row with a handle that shows that it can be dragged. More can be added below the content.
[[nodiscard]] winrt::Microsoft::UI::Xaml::Controls::StackPanel CreateDraggableRow(
    winrt::Microsoft::UI::Xaml::FrameworkElement const& content);

// Without its handle, the row looks like any other. It then has to be blocked as well, see below.
void ShowDragHandle(winrt::Microsoft::UI::Xaml::Controls::StackPanel const& row, bool isVisible);

// order tells, from top to bottom, which place each row had at first. moved is the row that the user has
// dragged.
using RowsArranged = std::function<void(const std::vector<size_t>& order, size_t moved)>;

// Adds rows that the user can arrange.
// isBlocked gets every element below the mouse. If it returns true for one, nothing moves.
void AddDraggableRows(winrt::Microsoft::UI::Xaml::Controls::StackPanel const& card,
                      const std::vector<winrt::Microsoft::UI::Xaml::Controls::StackPanel>& rows,
                      ErrorReporter& errors, RowsArranged finished,
                      std::function<bool(winrt::Microsoft::UI::Xaml::UIElement const&)> isBlocked = {});

} // namespace slipway
