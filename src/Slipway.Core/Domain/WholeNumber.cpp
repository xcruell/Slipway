#include "Slipway.Core/Domain/WholeNumber.h"

#include <algorithm>
#include <cstdint>

namespace slipway
{

std::optional<int> ParseWholeNumber(std::wstring_view text, NumberRange range)
{
    if (text.empty())
    {
        return std::nullopt;
    }
    int64_t number = 0;
    for (const wchar_t letter : text)
    {
        if (letter < L'0' || letter > L'9')
        {
            return std::nullopt;
        }
        number = number * 10 + (letter - L'0');
        if (number > range.most)
        {
            return std::nullopt;
        }
    }
    return number < range.least ? std::nullopt : std::optional{static_cast<int>(number)};
}

int StepNumber(std::wstring_view text, int steps, NumberRange range)
{
    const auto number = ParseWholeNumber(text, range);
    if (!number)
    {
        return range.least;
    }
    return static_cast<int>(
        std::clamp<int64_t>(int64_t{*number} + steps, int64_t{range.least}, int64_t{range.most}));
}

} // namespace slipway
