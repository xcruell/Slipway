#pragma once

#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <span>
#include <string>

#include "Slipway.Core/Domain/FileError.h"
#include "Slipway.Core/Domain/Result.h"
#include "Slipway.Core/Platform/ProgramFolders.h"

namespace slipway
{

// The whole program folder, packed into the launcher by SingleProgram.ps1. The launcher is then the
// only file that a user needs.
struct EmbeddedProgram
{
    // The version and a checksum, such as 0.1.0-1a2b3c4d. Different for every build, and suitable as the name
    // of a folder.
    std::wstring id;
    std::span<const uint8_t> data;
};

// Empty if the running program contains nothing.
[[nodiscard]] std::optional<EmbeddedProgram> FindEmbeddedProgram();

// Makes sure that folder contains the program, which takes a moment only the first time. If something was
// interrupted before or is missing, everything is written again. Only for a folder that belongs to the
// program alone.
[[nodiscard]] std::optional<FileError> Unpack(const ProgramIdentity& identity, const EmbeddedProgram& program,
                                              const std::filesystem::path& folder);

struct ProgramToStart
{
    std::filesystem::path file;
    // Before those of the user. Not empty if this start has to install the program first.
    std::wstring arguments;
};

// Finds out what a single program has to start, and unpacks it if necessary:
// - Nothing is installed yet: the program unpacks itself into installed.
// - The same or a newer version is there, for example after an update: that one.
// - An older one is there: the program unpacks itself into updates and replaces it like any other update. The
//   old files then go to the recycle bin. InUse if the old version is still open.
// Empty if another start is already installing it. Never writes into a folder with something else in it.
[[nodiscard]] Result<std::optional<ProgramToStart>> PrepareProgram(const ProgramIdentity& identity,
                                                                   const EmbeddedProgram& program,
                                                                   const std::filesystem::path& installed,
                                                                   const std::filesystem::path& updates);

// Prepares it and starts it, while no other start does the same. A process of the old version that only waits
// for the next start ends by itself. If one of its windows is open, mayClose decides whether it is closed or
// nothing happens. InUse if the old version stays open nevertheless.
[[nodiscard]] std::optional<FileError> StartEmbeddedProgram(const ProgramIdentity& identity,
                                                            const EmbeddedProgram& program,
                                                            const std::wstring& arguments,
                                                            const std::function<bool()>& mayClose);

} // namespace slipway
