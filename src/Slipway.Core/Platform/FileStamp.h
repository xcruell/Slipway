#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include <Windows.h>

#include "Slipway.Core/Domain/Result.h"

namespace slipway
{

// Tells one state of a file from another without reading its content.
struct FileStamp
{
    uint64_t size{};
    // As Windows counts it, in steps of 100 nanoseconds.
    int64_t lastWrite{};

    [[nodiscard]] bool operator==(const FileStamp&) const = default;
};

// file only needs the right to read attributes.
[[nodiscard]] Result<FileStamp> StampOf(HANDLE file, const std::wstring& path);

// path has to be complete. Follows links. Never downloads anything from a cloud.
[[nodiscard]] Result<FileStamp> StampOf(const std::wstring& path);

} // namespace slipway
