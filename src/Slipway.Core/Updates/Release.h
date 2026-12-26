#pragma once

#include <cstdint>
#include <string>
#include <string_view>

#include "Slipway.Core/Domain/Result.h"
#include "Slipway.Core/Domain/VersionNumber.h"
#include "Slipway.Core/Platform/ProgramFolders.h"

namespace slipway
{

struct Release
{
    VersionNumber version;
    // The zip file with the program folder, as the package script creates it.
    std::wstring downloadUrl;
    uint64_t size{};
    // As lowercase hexadecimal digits.
    std::wstring sha256;
};

// Reads the reply of GitHub. Fails unless there is exactly the expected file with a checksum. Call only on a
// thread with COM.
[[nodiscard]] Result<Release> ParseRelease(const ProgramIdentity& program, std::string_view reply);

} // namespace slipway
