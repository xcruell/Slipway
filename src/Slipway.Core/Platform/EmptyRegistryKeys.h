#pragma once

#include <filesystem>

namespace slipway
{

// Removes a key of the current user that contains nothing any more, and then those above it as long as they
// are empty as well. Stops at last, which it removes too if it is empty. Returns a Windows error code. A
// missing key is no error.
[[nodiscard]] long RemoveEmptyKeys(std::filesystem::path key, const std::filesystem::path& last);

} // namespace slipway
