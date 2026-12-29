#pragma once

#include <optional>
#include <string_view>

namespace slipway
{

struct NumberRange
{
    int least{};
    int most{};
};

// Empty if text is not a whole number within range. Only digits count, neither signs nor spaces.
[[nodiscard]] std::optional<int> ParseWholeNumber(std::wstring_view text, NumberRange range);

// The number in text, moved by steps but never beyond range. Starts at the least number if there is none.
[[nodiscard]] int StepNumber(std::wstring_view text, int steps, NumberRange range);

} // namespace slipway
