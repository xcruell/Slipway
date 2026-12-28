#pragma once

#include <filesystem>
#include <optional>

#include "Slipway.Core/Domain/VersionNumber.h"

namespace slipway
{

// The version that a program file states about itself. Empty if it has none or cannot be read.
[[nodiscard]] std::optional<VersionNumber> VersionOf(const std::filesystem::path& program);

} // namespace slipway
