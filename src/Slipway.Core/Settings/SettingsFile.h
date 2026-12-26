#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "Slipway.Core/Domain/Result.h"
#include "Slipway.Core/Platform/Json.h"
#include "Slipway.Core/Platform/ProgramFolders.h"

namespace slipway
{

// A JSON file with settings that several windows of a program share. Entries it contains but nobody here
// knows, for example from a newer version, are kept.
class SettingsFile
{
public:
    SettingsFile(std::filesystem::path file, const ProgramIdentity& program);

    // Null if the file does not exist.
    [[nodiscard]] Result<JsonObject> Load() const;
    // Returns the error that prevented saving, if any. Only what differs between previous and current is
    // written, so that several windows do not undo each other's changes. Without previous, everything is
    // written, and those of optionalNames that current lacks are removed.
    [[nodiscard]] std::optional<FileError> Save(const JsonObject& current, const JsonObject& previous,
                                                const std::vector<const wchar_t*>& optionalNames) const;

private:
    std::filesystem::path m_file;
    std::wstring m_mutexName;
};

} // namespace slipway
