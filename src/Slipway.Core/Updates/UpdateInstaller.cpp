#include "Slipway.Core/Updates/UpdateInstaller.h"

#include <algorithm>
#include <fstream>
#include <future>
#include <iterator>
#include <memory>
#include <sstream>

#include <Windows.h>
#include <wil/result.h>

#include "Slipway.Core/Domain/FileName.h"
#include "Slipway.Core/Domain/Result.h"
#include "Slipway.Core/Platform/Utf8.h"

namespace slipway
{

namespace fs = std::filesystem;

namespace
{

// Lies in the app folder and names all files and folders directly in the program folder, one per line.
constexpr const wchar_t* ContentsName = L"package-contents.txt";

constexpr const wchar_t* BackupName = L"Previous version";

using Names = std::vector<std::wstring>;

Result<Names> ReadContents(const ProgramIdentity& program, const fs::path& folder)
{
    const fs::path path = folder / AppFolderName / ContentsName;
    std::ifstream file{path, std::ios::binary};
    if (!file.is_open())
    {
        return FileError::FromWin32(ERROR_FILE_NOT_FOUND, path);
    }
    const auto damaged = FileError::FromWin32(ERROR_FILE_CORRUPT, path);
    const std::string bytes{std::istreambuf_iterator<char>{file}, {}};
    const auto text = FromUtf8(bytes);
    if (file.bad() || !text)
    {
        return damaged;
    }
    Names names;
    std::wistringstream lines{*text};
    for (std::wstring name; std::getline(lines, name);)
    {
        if (name.ends_with(L'\r'))
        {
            name.pop_back();
        }
        // Also excludes paths, which could lead out of the folder.
        if (!IsValidFileName(name))
        {
            return damaged;
        }
        names.push_back(std::move(name));
    }
    const auto contains = [&](std::wstring_view name) {
        return std::ranges::find(names, name) != names.end();
    };
    return contains(AppFolderName) && contains(ProgramFileName(program)) ? Result{names} : damaged;
}

bool ContainsName(const Names& names, const std::wstring& name)
{
    return std::ranges::any_of(names, [&](const std::wstring& other) {
        return CompareStringOrdinal(other.c_str(), -1, name.c_str(), -1, TRUE) == CSTR_EQUAL;
    });
}

Names ExistingPaths(const fs::path& folder, const Names& names)
{
    Names paths;
    for (const std::wstring& name : names)
    {
        if (fs::exists(folder / name))
        {
            paths.push_back(folder / name);
        }
    }
    return paths;
}

// Empty if the operation did everything.
std::optional<FileError> FindError(const FileOperationOutcome& outcome, const fs::path& folder)
{
    if (outcome.error)
    {
        return outcome.error;
    }
    if (outcome.needsPermanentDeletion)
    {
        return FileError::FromWin32(ERROR_NOT_SUPPORTED, folder);
    }
    return outcome.wasCancelled ? std::optional{FileError::FromWin32(ERROR_CANCELLED, folder)} : std::nullopt;
}

// Starts an operation and waits for its end.
FileOperationOutcome WaitFor(const std::function<void(FileOperationService::Completion)>& start)
{
    // If the operation fails unexpectedly, the promise disappears and the future throws.
    auto promise = std::make_shared<std::promise<FileOperationOutcome>>();
    auto future = promise->get_future();
    start([promise = std::move(promise)](FileOperationOutcome outcome) {
        promise->set_value(std::move(outcome));
    });
    return future.get();
}

} // namespace

UpdateInstaller::UpdateInstaller(const ProgramIdentity& program, FileOperationService& files) noexcept
    : m_program{program}, m_files{files}
{
}

bool UpdateInstaller::IsProgramFolder(const ProgramIdentity& program, const fs::path& folder)
{
    return ReadContents(program, folder).HasValue();
}

std::optional<InstallationFailure> UpdateInstaller::Install(const fs::path& source, const fs::path& target)
{
    using Remaining = InstallationFailure::Remaining;

    const auto oldNames = ReadContents(m_program, target);
    const auto newNames = ReadContents(m_program, source);
    for (const auto* names : {&oldNames, &newNames})
    {
        if (!names->HasValue())
        {
            return InstallationFailure{names->Error(), Remaining::OldVersion};
        }
    }
    const Names newFiles = ExistingPaths(source, newNames.Value());
    if (newFiles.size() != newNames.Value().size())
    {
        return InstallationFailure{FileError::FromWin32(ERROR_FILE_CORRUPT, source), Remaining::OldVersion};
    }
    Names targets;
    for (const std::wstring& name : newNames.Value())
    {
        // A file of the user that happens to have the name of a new one.
        if (!ContainsName(oldNames.Value(), name) && fs::exists(target / name))
        {
            return InstallationFailure{FileError::FromWin32(ERROR_ALREADY_EXISTS, target / name),
                                       Remaining::OldVersion};
        }
        targets.push_back(target / name);
    }

    const auto created =
        WaitFor([&](auto completed) { m_files.CreateFolder(target, BackupName, std::move(completed)); });
    if (auto error = FindError(created, target))
    {
        return InstallationFailure{std::move(*error), Remaining::OldVersion};
    }
    const fs::path backup = created.created.at(0);
    const auto moved = WaitFor([&](auto completed) {
        m_files.Move(ExistingPaths(target, oldNames.Value()), backup, std::move(completed));
    });
    if (auto error = FindError(moved, target))
    {
        return PutBack(std::move(*error), backup, {}, moved.undo);
    }
    const auto copied = WaitFor(
        [&](auto completed) { m_files.Copy(newFiles, target, NameConflict::Ask, std::move(completed)); });
    if (auto error = FindError(copied, target))
    {
        return PutBack(std::move(*error), backup, targets, moved.undo);
    }
    if (auto error = Recycle({backup}))
    {
        return InstallationFailure{std::move(*error), Remaining::NewVersion, backup};
    }
    return std::nullopt;
}

InstallationFailure UpdateInstaller::PutBack(FileError error, const fs::path& backup,
                                             const std::vector<std::wstring>& newFiles,
                                             std::vector<UndoStep> undo)
{
    using Remaining = InstallationFailure::Remaining;

    // Whatever is there under these names was copied just now: the old files are all in the backup.
    Names copies;
    std::ranges::copy_if(newFiles, std::back_inserter(copies),
                         [](const std::wstring& path) { return fs::exists(path); });
    if (!copies.empty() && Recycle(copies))
    {
        return {std::move(error), Remaining::Incomplete, backup};
    }
    if (!undo.empty())
    {
        const auto restored = WaitFor([&](auto completed) { m_files.Undo(undo, std::move(completed)); });
        if (FindError(restored, {}))
        {
            return {std::move(error), Remaining::Incomplete, backup};
        }
    }
    if (!fs::is_empty(backup) || Recycle({backup}))
    {
        return {std::move(error), Remaining::Incomplete, backup};
    }
    return {std::move(error), Remaining::OldVersion};
}

std::optional<FileError> UpdateInstaller::Recycle(std::vector<std::wstring> paths)
{
    const std::wstring first = paths.front();
    return FindError(
        WaitFor([&](auto completed) { m_files.Recycle(std::move(paths), std::move(completed)); }), first);
}

} // namespace slipway
