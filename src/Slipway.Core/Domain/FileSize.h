#pragma once

#include <cstdint>
#include <string>

namespace slipway
{

// For example "1,46 KB".
[[nodiscard]] std::wstring FormatSize(uint64_t bytes);

} // namespace slipway
