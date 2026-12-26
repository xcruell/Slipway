#pragma once

#include <optional>
#include <string_view>

namespace slipway
{

// How well text fits to what the user has typed so far, the lower the better. Empty if a word of query does
// not appear in it. Ignores upper case and accents.
[[nodiscard]] std::optional<int> RankMatch(std::wstring_view query, std::wstring_view text);

} // namespace slipway
