#pragma once

#include <optional>
#include <string>

#include "Slipway.Core/Domain/FileError.h"
#include "Slipway.Core/Platform/ProgramFolders.h"

namespace slipway
{

// Shows files and folders in the file manager of the user: in program if it is installed, otherwise in the
// one of Windows. program has to understand --folder <folder> and --show <file>, and opens a window of its
// own for it. None of this waits for the other program.
class FileManager
{
public:
    explicit FileManager(const ProgramIdentity& program) noexcept;

    // For menus, such as "Show in Windows Explorer".
    [[nodiscard]] std::wstring Name() const;
    [[nodiscard]] std::optional<FileError> OpenFolder(const std::wstring& folder) const;
    // Opens the folder of the file, with the file selected.
    [[nodiscard]] std::optional<FileError> ShowFile(const std::wstring& file) const;

private:
    ProgramIdentity m_program;
};

} // namespace slipway
