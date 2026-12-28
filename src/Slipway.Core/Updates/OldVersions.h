#pragma once

#include <filesystem>
#include <vector>

#include "Slipway.Core/Platform/ProgramFolders.h"

namespace slipway
{

// Up to Slipway 0.2.0, the single program unpacked every version into a folder of its own below root. These are the
// ones that nobody needs any more: not newer than the program in own, and not running. If that is all there
// is, root itself. Empty if own is neither installed nor one of them, because the user may then still start
// the others.
[[nodiscard]] std::vector<std::filesystem::path> FindOldVersions(const ProgramIdentity& program,
                                                                 const std::filesystem::path& own,
                                                                 const std::filesystem::path& installed,
                                                                 const std::filesystem::path& root);

} // namespace slipway
