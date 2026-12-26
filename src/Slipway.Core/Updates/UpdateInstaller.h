#pragma once

#include <filesystem>
#include <optional>

#include "Slipway.Core/Domain/FileError.h"
#include "Slipway.Core/Operations/FileOperationService.h"
#include "Slipway.Core/Platform/ProgramFolders.h"

namespace slipway
{

struct InstallationFailure
{
    enum class Remaining
    {
        // Nothing has changed.
        OldVersion,
        // Everything is installed, only the old files are still in backup.
        NewVersion,
        // The old files could not be put back. They are in backup.
        Incomplete,
    };

    FileError error;
    Remaining remaining{};
    std::filesystem::path backup;
};

// Replaces the files of the program with those of another version. Touches only files that belong to it
// according to the list that the package script puts into the folder app. The old files wait in a folder next
// to the new ones until everything is there, and then go to the recycle bin as a whole.
class UpdateInstaller
{
public:
    UpdateInstaller(const ProgramIdentity& program, FileOperationService& files) noexcept;

    // False for folders that were not made by the package script, such as the output of a build.
    [[nodiscard]] static bool IsProgramFolder(const ProgramIdentity& program,
                                              const std::filesystem::path& folder);

    // Blocks until everything is done, so never call it on the thread of the FileOperationService. The
    // program must not run from target. If something fails, the old version is put back.
    [[nodiscard]] std::optional<InstallationFailure> Install(const std::filesystem::path& source,
                                                             const std::filesystem::path& target);

private:
    [[nodiscard]] InstallationFailure PutBack(FileError error, const std::filesystem::path& backup,
                                              const std::vector<std::wstring>& newFiles,
                                              std::vector<UndoStep> undo);
    [[nodiscard]] std::optional<FileError> Recycle(std::vector<std::wstring> paths);

    ProgramIdentity m_program;
    FileOperationService& m_files;
};

} // namespace slipway
