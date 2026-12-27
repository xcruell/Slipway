#pragma once

#include <filesystem>
#include <optional>
#include <span>
#include <string>

#include <Windows.h>
#include <wil/resource.h>

#include "Slipway.Core/Domain/FileError.h"
#include "Slipway.Core/Platform/Sha256.h"

namespace slipway
{

// A new file whose content has to match a checksum.
class CheckedFile
{
public:
    explicit CheckedFile(std::filesystem::path path);

    // Fails if the file already exists.
    [[nodiscard]] std::optional<FileError> Create();
    [[nodiscard]] std::optional<FileError> Write(std::span<const char> bytes);
    // Closes the file. sha256 consists of lowercase hexadecimal digits.
    [[nodiscard]] std::optional<FileError> Finish(const std::wstring& sha256);

private:
    std::filesystem::path m_path;
    wil::unique_hfile m_file;
    Sha256 m_checksum;
};

} // namespace slipway
