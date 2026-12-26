#include "Slipway.Core/Updates/UpdateService.h"

#include <format>
#include <string>
#include <utility>

#include <Windows.h>
#include <winhttp.h>
#include <wil/filesystem.h>
#include <wil/result.h>
#include <wil/stl.h>
#include <wil/win32_helpers.h>

#include "Slipway.Core/Platform/HttpsRequest.h"
#include "Slipway.Core/Platform/ProgramStart.h"
#include "Slipway.Core/Updates/CheckedFile.h"
#include "Slipway.Core/Updates/UpdateInstaller.h"

namespace slipway
{

namespace fs = std::filesystem;

namespace
{

constexpr unsigned long Success = 200;
constexpr unsigned long NotFound = 404;
// A reply is usually a few kilobytes long.
constexpr size_t MaximumReplySize = 4 * 1024 * 1024;

FileError UnexpectedReply(const std::wstring& url)
{
    return FileError::FromWin32(ERROR_WINHTTP_INVALID_SERVER_RESPONSE, url);
}

Result<std::optional<Release>> AskForLatest(const ProgramIdentity& program, std::stop_token stop)
{
    const std::wstring address =
        std::format(L"https://api.github.com/repos/{}/releases/latest", program.repository);
    std::string reply;
    const auto status = HttpsGet(program, address, stop, [&](std::span<const char> bytes) {
        if (reply.size() <= MaximumReplySize)
        {
            reply.append(bytes.data(), bytes.size());
        }
    });
    if (!status.HasValue())
    {
        return status.Error();
    }
    if (status.Value() == NotFound)
    {
        return std::optional<Release>{};
    }
    if (status.Value() != Success || reply.size() > MaximumReplySize)
    {
        return UnexpectedReply(address);
    }
    const auto release = ParseRelease(program, reply);
    return release.HasValue() ? Result{std::optional{release.Value()}} : release.Error();
}

std::optional<FileError> SaveRelease(const ProgramIdentity& program, const Release& release,
                                     const fs::path& path, std::stop_token stop,
                                     const UpdateService::Progress& progress)
{
    CheckedFile file{path};
    if (auto error = file.Create())
    {
        return error;
    }
    // Also stops the request if the file cannot be written, or gets longer than announced.
    std::stop_source abort;
    const std::stop_callback forward{stop, [&abort] { abort.request_stop(); }};
    std::optional<FileError> error;
    uint64_t received = 0;
    int percent = -1;
    const auto status =
        HttpsGet(program, release.downloadUrl, abort.get_token(), [&](std::span<const char> bytes) {
            received += bytes.size();
            if (!error)
            {
                error = received > release.size ? FileError::FromWin32(ERROR_FILE_CORRUPT, path)
                                                : file.Write(bytes);
            }
            if (error)
            {
                abort.request_stop();
                return;
            }
            if (const int now = static_cast<int>(received * 100 / release.size); now != percent)
            {
                percent = now;
                progress(percent);
            }
        });
    if (error)
    {
        return error;
    }
    if (!status.HasValue())
    {
        return status.Error();
    }
    return status.Value() == Success ? file.Finish(release.sha256) : UnexpectedReply(release.downloadUrl);
}

} // namespace

Result<fs::path> UnpackProgram(const ProgramIdentity& program, const fs::path& zip)
{
    const fs::path folder = zip.parent_path();
    // Part of Windows 10 and later. It never writes outside of the given folder.
    const fs::path tar = fs::path{wil::GetSystemDirectoryW<std::wstring>()} / L"tar.exe";
    if (auto error = RunTool(tar, std::format(L"-xf \"{}\" -C \"{}\"", zip.wstring(), folder.wstring())))
    {
        return std::move(*error);
    }
    const fs::path unpacked = folder / program.name;
    if (!UpdateInstaller::IsProgramFolder(program, unpacked))
    {
        return FileError::FromWin32(ERROR_FILE_CORRUPT, zip);
    }
    return unpacked;
}

UpdateService::UpdateService(const ProgramIdentity& program, ShellThread& thread, FileOperationService& files,
                             fs::path folder)
    : m_program{program}, m_thread{thread}, m_files{files}, m_folder{std::move(folder)}
{
}

void UpdateService::FindLatest(std::stop_token stop, FindCompletion completed)
{
    m_thread.Post([program = m_program, stop, completed = std::move(completed)] {
        completed(AskForLatest(program, stop));
    });
}

void UpdateService::Download(Release release, std::stop_token stop, Progress progress,
                             DownloadCompletion completed)
{
    const auto download = [program = m_program, folder = m_folder, release = std::move(release), stop,
                           progress = std::move(progress), completed] {
        if (const HRESULT result = wil::CreateDirectoryDeepNoThrow(folder.c_str()); FAILED(result))
        {
            completed(FileError::FromHresult(result, folder));
            return;
        }
        const fs::path zip = folder / L"program.zip";
        if (auto error = SaveRelease(program, release, zip, stop, progress))
        {
            completed(std::move(*error));
            return;
        }
        completed(UnpackProgram(program, zip));
    };
    // An earlier download may have been interrupted.
    EmptyFolder([&thread = m_thread, download, completed](std::optional<FileError> error) {
        if (error)
        {
            completed(std::move(*error));
            return;
        }
        thread.Post(download);
    });
}

void UpdateService::RemoveDownload(unsigned long processId, CleanupCompletion completed)
{
    m_thread.Post([this, processId, completed = std::move(completed)] {
        WaitForProcess(processId);
        EmptyFolder(completed);
    });
}

void UpdateService::EmptyFolder(CleanupCompletion completed)
{
    if (!fs::exists(m_folder))
    {
        completed(std::nullopt);
        return;
    }
    m_files.Recycle({m_folder}, [folder = m_folder, completed](FileOperationOutcome outcome) {
        if (!outcome.error && (outcome.needsPermanentDeletion || outcome.wasCancelled))
        {
            outcome.error =
                FileError::FromWin32(outcome.wasCancelled ? ERROR_CANCELLED : ERROR_NOT_SUPPORTED, folder);
        }
        completed(std::move(outcome.error));
    });
}

} // namespace slipway
