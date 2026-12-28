#pragma once

#include <chrono>
#include <filesystem>
#include <optional>
#include <string>

#include "Slipway.Core/Domain/FileError.h"

namespace slipway
{

// The current folder of a program that starts. It stays in use as long as the program runs.
enum class StartFolder
{
    // Where the program file lies.
    OfProgram,
    // The one of this process, for arguments with relative paths.
    Current,
};

// Does not wait for the program.
[[nodiscard]] std::optional<FileError> StartProgram(const std::filesystem::path& program,
                                                    const std::wstring& arguments,
                                                    StartFolder folder = StartFolder::OfProgram);

// Runs a command line tool without a window and waits for it. Any exit code but 0 counts as damaged input.
[[nodiscard]] std::optional<FileError> RunTool(const std::filesystem::path& program,
                                               const std::wstring& arguments);

// Returns at once if there is no such process any more.
void WaitForProcess(unsigned long processId);

// Whether another process than this one runs this program file.
[[nodiscard]] bool IsRunningElsewhere(const std::filesystem::path& program);

// Waits until no other process runs this program file, but not longer than limit.
void WaitForProgram(const std::filesystem::path& program, std::chrono::milliseconds limit);

// A program that starts now may be ended at any moment.
[[nodiscard]] bool IsWindowsShuttingDown() noexcept;

} // namespace slipway
