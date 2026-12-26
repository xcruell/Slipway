#pragma once

#include <filesystem>
#include <functional>
#include <optional>
#include <stop_token>

#include "Slipway.Core/Domain/Result.h"
#include "Slipway.Core/Operations/FileOperationService.h"
#include "Slipway.Core/Platform/ShellThread.h"
#include "Slipway.Core/Updates/Release.h"

namespace slipway
{

// Asks GitHub for the newest version of the program and downloads it. Does so only when called, never by
// itself.
class UpdateService
{
public:
    // Without a value if nothing has been published yet. All callbacks run on background threads.
    using FindCompletion = std::function<void(Result<std::optional<Release>>)>;
    // The unpacked program folder.
    using DownloadCompletion = std::function<void(Result<std::filesystem::path>)>;
    using Progress = std::function<void(int percent)>;
    using CleanupCompletion = std::function<void(std::optional<FileError>)>;

    // Everything is downloaded into folder, which belongs to this class alone.
    UpdateService(const ProgramIdentity& program, ShellThread& thread, FileOperationService& files,
                  std::filesystem::path folder);

    void FindLatest(std::stop_token stop, FindCompletion completed);
    // Checks the file against the checksum before it is unpacked.
    void Download(Release release, std::stop_token stop, Progress progress, DownloadCompletion completed);
    // Moves the download to the recycle bin once the process that uses it has ended.
    void RemoveDownload(unsigned long processId, CleanupCompletion completed);

private:
    void EmptyFolder(CleanupCompletion completed);

    ProgramIdentity m_program;
    ShellThread& m_thread;
    FileOperationService& m_files;
    std::filesystem::path m_folder;
};

// Unpacks a zip file with a program folder and returns this folder.
[[nodiscard]] Result<std::filesystem::path> UnpackProgram(const ProgramIdentity& program,
                                                          const std::filesystem::path& zip);

} // namespace slipway
