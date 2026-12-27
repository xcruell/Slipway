#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "Slipway.Core/Platform/FileStamp.h"

namespace slipway
{

struct WrittenFile
{
    FileStamp stamp;
    // Where the old version still lies, in the rare case that it could not be removed.
    std::optional<std::wstring> leftover;
};

// Writes a whole file so that there is always a complete one: first to a temporary file beside it, which is
// read again and compared, and then takes its place. Permissions, attributes and the creation date stay. If
// anything fails, the old file remains.
//
// expected is the state that may be replaced, or nothing if there must not be a file yet. Fails with
// AlreadyExists if something else is there.
[[nodiscard]] Result<WrittenFile> WriteFileSafely(const std::wstring& path, std::string_view bytes,
                                                  const std::optional<FileStamp>& expected);

} // namespace slipway
