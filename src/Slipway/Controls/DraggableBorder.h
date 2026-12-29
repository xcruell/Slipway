#pragma once

#include "Slipway/Composition/ErrorReporter.h"

namespace slipway
{

// A border between two parts of the window that the user can move sideways. Its bar only appears under the
// mouse. drag receives the distance since the last call, and reset follows a double click.
[[nodiscard]] winrt::Microsoft::UI::Xaml::Controls::Primitives::Thumb CreateDraggableBorder(
    std::wstring_view name, ErrorReporter& errors, std::function<void(double distance)> drag,
    std::function<void()> reset);

} // namespace slipway
