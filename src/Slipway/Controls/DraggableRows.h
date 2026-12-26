#pragma once

#include "Slipway/Composition/ErrorReporter.h"

namespace slipway
{

// A row with a handle that shows that it can be dragged. More can be added below the content.
[[nodiscard]] winrt::Microsoft::UI::Xaml::Controls::StackPanel CreateDraggableRow(
    winrt::Microsoft::UI::Xaml::FrameworkElement const& content);

// Adds rows that the user can arrange. finished gets, from top to bottom, which place each had at first.
// isBlocked gets every element below the mouse. If it returns true for one, nothing moves.
void AddDraggableRows(winrt::Microsoft::UI::Xaml::Controls::StackPanel const& card,
                      const std::vector<winrt::Microsoft::UI::Xaml::Controls::StackPanel>& rows,
                      ErrorReporter& errors, std::function<void(const std::vector<size_t>& order)> finished,
                      std::function<bool(winrt::Microsoft::UI::Xaml::UIElement const&)> isBlocked = {});

} // namespace slipway
