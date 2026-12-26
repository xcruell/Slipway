#pragma once

#include <optional>

namespace slipway
{

// How many lines one notch of the mouse wheel scrolls, as chosen in the Windows settings.
// Empty if the user chose to scroll a whole page.
[[nodiscard]] std::optional<int> WheelScrollLines();

} // namespace slipway
