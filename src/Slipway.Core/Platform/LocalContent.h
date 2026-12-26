#pragma once

#include <cstdint>

namespace slipway
{

// False for files that a cloud service downloads as soon as somebody reads them. attributes are those of
// Windows, for example from GetFileAttributes.
[[nodiscard]] bool HasLocalContent(uint32_t attributes) noexcept;

} // namespace slipway
