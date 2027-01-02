#pragma once

#include <filesystem>
#include <optional>

#include "Slipway.Core/Platform/ProgramFolders.h"

namespace slipway
{

// The entry under "App Paths" of the current user, where other programs look for one. It is never written
// without the user, and needs no administrator rights. Failures are unexpected and therefore thrown.

// False as well if the entry leads to another copy of the program.
[[nodiscard]] bool IsRegistered(const ProgramIdentity& program, const std::filesystem::path& file);

void Register(const ProgramIdentity& program, const std::filesystem::path& file);

// What another program has written. Empty without an entry. The file may be gone in the meantime.
[[nodiscard]] std::optional<std::filesystem::path> FindRegistered(const ProgramIdentity& program);

// Where the program is registered, or where it unpacks itself. Empty if there is no file.
[[nodiscard]] std::optional<std::filesystem::path> FindInstalled(const ProgramIdentity& program);

// Leaves nothing behind.
void Unregister(const ProgramIdentity& program);

} // namespace slipway
