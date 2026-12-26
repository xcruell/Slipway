#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace slipway
{

[[nodiscard]] std::string ToUtf8(std::wstring_view text);

// Empty if the bytes are not valid UTF-8.
[[nodiscard]] std::optional<std::wstring> FromUtf8(std::string_view bytes);

} // namespace slipway
