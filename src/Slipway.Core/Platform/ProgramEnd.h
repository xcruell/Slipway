#pragma once

#include <chrono>
#include <filesystem>

#include "Slipway.Core/Platform/ProgramFolders.h"

namespace slipway
{

// Ends the process that only waits for the next start of the program, and closes the windows of everybody who
// runs this program file, like a click on their close button. A program may ask its user first, and may stay
// open. Waits until nobody runs the file any more, but not longer than limit.
void CloseProgram(const ProgramIdentity& identity, const std::filesystem::path& program,
                  std::chrono::milliseconds limit);

} // namespace slipway
