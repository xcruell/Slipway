#include "Slipway.Core/Operations/FileOperationService.h"

#include <algorithm>
#include <utility>

#include <Windows.h>
#include <ShObjIdl_core.h>
#include <shellapi.h>
#include <sherrors.h>
#include <shlobj_core.h>
#include <wil/com.h>
#include <wil/result.h>

#include "Slipway.Core/Domain/FileName.h"
#include "Slipway.Core/Domain/FolderPath.h"
#include "Slipway.Core/Domain/Result.h"
#include "Slipway.Core/Operations/OperationRecorder.h"
#include "Slipway.Core/Shell/ShellItems.h"

namespace slipway
{

namespace
{

constexpr DWORD RecycleFlags =
    FOF_ALLOWUNDO | FOFX_RECYCLEONDELETE | FOF_WANTNUKEWARNING | FOF_NOCONFIRMATION;
constexpr DWORD CopyFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMMKDIR;

// Adds the changes to the operation. Nothing happens before all of them could be added.
using Preparation = std::function<std::optional<FileError>(IFileOperation& operation)>;

struct Options
{
    DWORD flags{};
    std::wstring targetFolder;
    bool isPermanentDeletionAllowed{};
};

FileOperationOutcome Run(WindowsDialogs dialogs, const Options& options, const Preparation& prepare)
{
    const auto operation = wil::CoCreateInstance<IFileOperation>(CLSID_FileOperation, CLSCTX_ALL);
    DWORD flags = options.flags;
    if (dialogs == WindowsDialogs::Suppress)
    {
        flags |= FOF_SILENT | FOF_NOERRORUI;
    }
    THROW_IF_FAILED(operation->SetOperationFlags(flags));
    if (auto error = prepare(*operation))
    {
        return {.error = std::move(error)};
    }

    const auto recorder = Microsoft::WRL::Make<OperationRecorder>(
        options.targetFolder, options.isPermanentDeletionAllowed,
        dialogs == WindowsDialogs::Suppress && WI_IsFlagClear(options.flags, FOF_RENAMEONCOLLISION));
    THROW_IF_NULL_ALLOC(recorder);
    DWORD cookie = 0;
    THROW_IF_FAILED(operation->Advise(recorder.Get(), &cookie));
    const HRESULT result = operation->PerformOperations();
    THROW_IF_FAILED(operation->Unadvise(cookie));
    BOOL wasAborted = FALSE;
    THROW_IF_FAILED(operation->GetAnyOperationsAborted(&wasAborted));

    FileOperationOutcome outcome = recorder->TakeOutcome();
    if (outcome.needsPermanentDeletion || outcome.error)
    {
        return outcome;
    }
    if (wasAborted || result == COPYENGINE_E_USER_CANCELLED || result == HRESULT_FROM_WIN32(ERROR_CANCELLED))
    {
        outcome.wasCancelled = true;
    }
    else if (FAILED(result))
    {
        outcome.error = FileError::FromHresult(result, options.targetFolder);
    }
    return outcome;
}

// Windows would only show a message, and report it as cancelled by the user.
std::optional<FileError> CheckTarget(const std::vector<std::wstring>& paths, const std::wstring& folder)
{
    for (const std::wstring& path : paths)
    {
        const std::wstring inside = path + L'\\';
        const std::wstring target = folder + L'\\';
        if (target.size() >= inside.size() &&
            CompareStringOrdinal(target.c_str(), static_cast<int>(inside.size()), inside.c_str(),
                                 static_cast<int>(inside.size()), TRUE) == CSTR_EQUAL)
        {
            return FileError{FileErrorKind::IntoItself, ERROR_INVALID_PARAMETER, path};
        }
    }
    return std::nullopt;
}

// Windows would try to empty a drive or share if it cannot delete or move it as a whole.
std::optional<FileError> CheckRemovable(const std::vector<std::wstring>& paths)
{
    const auto root = std::ranges::find_if(paths, IsRoot);
    return root == paths.end() ? std::nullopt
                               : std::optional{FileError::FromWin32(ERROR_ACCESS_DENIED, *root)};
}

std::optional<FileError> ForEachItem(const std::vector<std::wstring>& paths,
                                     const std::function<HRESULT(IShellItem* item)>& add)
{
    const auto items = FindShellItems(paths);
    if (!items.HasValue())
    {
        return items.Error();
    }
    for (const auto& item : items.Value())
    {
        THROW_IF_FAILED(add(item.get()));
    }
    return std::nullopt;
}

// Fills a file that was just created and is still empty.
std::optional<FileError> FillFile(const std::wstring& path, const std::vector<uint8_t>& content)
{
    const wil::unique_hfile file{CreateFileW(ToExtendedPath(path).c_str(), GENERIC_WRITE, 0, nullptr,
                                             OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr)};
    DWORD written = 0;
    if (!file ||
        !WriteFile(file.get(), content.data(), static_cast<DWORD>(content.size()), &written, nullptr))
    {
        return FileError::FromWin32(GetLastError(), path);
    }
    return std::nullopt;
}

// Fills a file that was just created and is still empty.
std::optional<FileError> WriteLink(const std::wstring& path, IShellItem* item, const std::wstring& target)
{
    wil::unique_cotaskmem_ptr<ITEMIDLIST_ABSOLUTE> id;
    THROW_IF_FAILED(SHGetIDListFromObject(item, wil::out_param(id)));
    const auto link = wil::CoCreateInstance<IShellLinkW>(CLSID_ShellLink);
    THROW_IF_FAILED(link->SetIDList(id.get()));
    // Programs expect the folder of their file as current folder.
    THROW_IF_FAILED(link->SetWorkingDirectory(target.substr(0, target.rfind(L'\\') + 1).c_str()));
    const HRESULT result = link.query<IPersistFile>()->Save(path.c_str(), TRUE);
    return FAILED(result) ? std::optional{FileError::FromHresult(result, path)} : std::nullopt;
}

std::optional<FileError> CheckName(const std::wstring& name)
{
    return IsValidFileName(name)
               ? std::nullopt
               : std::optional{FileError{FileErrorKind::InvalidName, ERROR_INVALID_NAME, name}};
}

} // namespace

FileOperationService::FileOperationService(ShellThread& thread, WindowsDialogs dialogs) noexcept
    : m_thread{thread}, m_dialogs{dialogs}
{
}

void FileOperationService::Copy(std::vector<std::wstring> paths, std::wstring folder, NameConflict conflict,
                                Completion completed)
{
    m_thread.Post([=, dialogs = m_dialogs] {
        const DWORD flags =
            conflict == NameConflict::KeepBoth ? CopyFlags | FOF_RENAMEONCOLLISION : CopyFlags;
        completed(Run(dialogs, {flags, folder}, [&](IFileOperation& operation) -> std::optional<FileError> {
            if (auto error = CheckTarget(paths, folder))
            {
                return error;
            }
            const auto target = FindShellItem(folder);
            if (!target.HasValue())
            {
                return target.Error();
            }
            return ForEachItem(paths, [&](IShellItem* item) {
                return operation.CopyItem(item, target.Value().get(), nullptr, nullptr);
            });
        }));
    });
}

void FileOperationService::Move(std::vector<std::wstring> paths, std::wstring folder, Completion completed)
{
    m_thread.Post([=, dialogs = m_dialogs] {
        completed(
            Run(dialogs, {CopyFlags, folder}, [&](IFileOperation& operation) -> std::optional<FileError> {
                if (auto error = CheckTarget(paths, folder))
                {
                    return error;
                }
                if (auto error = CheckRemovable(paths))
                {
                    return error;
                }
                const auto target = FindShellItem(folder);
                if (!target.HasValue())
                {
                    return target.Error();
                }
                return ForEachItem(paths, [&](IShellItem* item) {
                    return operation.MoveItem(item, target.Value().get(), nullptr, nullptr);
                });
            }));
    });
}

void FileOperationService::Rename(std::vector<Renaming> renamings, Completion completed)
{
    m_thread.Post([=, dialogs = m_dialogs] {
        const std::wstring& first = renamings.front().path;
        const std::wstring folder = first.substr(0, first.rfind(L'\\'));
        FileOperationOutcome outcome =
            Run(dialogs, {FOF_ALLOWUNDO, folder}, [&](IFileOperation& operation) -> std::optional<FileError> {
                for (const Renaming& renaming : renamings)
                {
                    if (auto error = CheckName(renaming.newName))
                    {
                        return error;
                    }
                    if (auto error = CheckRemovable({renaming.path}))
                    {
                        return error;
                    }
                    const auto item = FindShellItem(renaming.path);
                    if (!item.HasValue())
                    {
                        return item.Error();
                    }
                    THROW_IF_FAILED(
                        operation.RenameItem(item.Value().get(), renaming.newName.c_str(), nullptr));
                }
                return std::nullopt;
            });
        // An old name may be in use by another entry until that has its own old name again.
        std::ranges::reverse(outcome.undo);
        completed(std::move(outcome));
    });
}

void FileOperationService::CreateFolder(std::wstring folder, std::wstring name, Completion completed)
{
    m_thread.Post([=, dialogs = m_dialogs] {
        completed(Run(dialogs, {FOF_ALLOWUNDO | FOF_RENAMEONCOLLISION, folder},
                      [&](IFileOperation& operation) -> std::optional<FileError> {
                          if (auto error = CheckName(name))
                          {
                              return error;
                          }
                          return ForEachItem({folder}, [&](IShellItem* target) {
                              return operation.NewItem(target, FILE_ATTRIBUTE_DIRECTORY, name.c_str(),
                                                       nullptr, nullptr);
                          });
                      }));
    });
}

void FileOperationService::CreateFile(std::wstring folder, std::wstring name, NewFileType type,
                                      Completion completed)
{
    m_thread.Post([=, dialogs = m_dialogs] {
        FileOperationOutcome outcome =
            Run(dialogs, {FOF_ALLOWUNDO | FOF_RENAMEONCOLLISION, folder},
                [&](IFileOperation& operation) -> std::optional<FileError> {
                    if (auto error = CheckName(name))
                    {
                        return error;
                    }
                    if (type.templateFile.empty())
                    {
                        return ForEachItem({folder}, [&](IShellItem* target) {
                            return operation.NewItem(target, FILE_ATTRIBUTE_NORMAL, name.c_str(), nullptr,
                                                     nullptr);
                        });
                    }
                    const auto target = FindShellItem(folder);
                    return target.HasValue()
                               ? ForEachItem({type.templateFile},
                                             [&](IShellItem* source) {
                                                 return operation.CopyItem(source, target.Value().get(),
                                                                           name.c_str(), nullptr);
                                             })
                               : std::optional{target.Error()};
                });
        if (!outcome.error && !type.content.empty() && !outcome.created.empty())
        {
            outcome.error = FillFile(outcome.created.front(), type.content);
        }
        completed(std::move(outcome));
    });
}

void FileOperationService::CreateLinks(std::wstring folder, std::vector<NewLink> links, Completion completed)
{
    m_thread.Post([=, dialogs = m_dialogs] {
        // Before creating anything, so that a missing one leaves no empty file behind.
        std::vector<std::wstring> paths;
        std::ranges::transform(links, std::back_inserter(paths), &NewLink::target);
        const auto targets = FindShellItems(paths);
        if (!targets.HasValue())
        {
            completed({.error = targets.Error()});
            return;
        }
        FileOperationOutcome outcome =
            Run(dialogs, {FOF_ALLOWUNDO | FOF_RENAMEONCOLLISION, folder},
                [&](IFileOperation& operation) -> std::optional<FileError> {
                    for (const NewLink& link : links)
                    {
                        if (auto error = CheckName(link.name))
                        {
                            return error;
                        }
                    }
                    return ForEachItem({folder}, [&](IShellItem* target) {
                        for (const NewLink& link : links)
                        {
                            RETURN_IF_FAILED(operation.NewItem(target, FILE_ATTRIBUTE_NORMAL,
                                                               link.name.c_str(), nullptr, nullptr));
                        }
                        return S_OK;
                    });
                });
        // Without an error, there is one new file for each, in the same order.
        const bool isComplete = !outcome.error && outcome.created.size() == links.size();
        for (size_t index = 0; isComplete && !outcome.error && index < links.size(); ++index)
        {
            outcome.error =
                WriteLink(outcome.created[index], targets.Value()[index].get(), links[index].target);
        }
        completed(std::move(outcome));
    });
}

void FileOperationService::Recycle(std::vector<std::wstring> paths, Completion completed)
{
    m_thread.Post([=, dialogs = m_dialogs] {
        completed(Run(dialogs, {RecycleFlags}, [&](IFileOperation& operation) {
            const auto error = CheckRemovable(paths);
            return error ? error : ForEachItem(paths, [&](IShellItem* item) {
                return operation.DeleteItem(item, nullptr);
            });
        }));
    });
}

void FileOperationService::DeletePermanently(std::vector<std::wstring> paths, Completion completed)
{
    m_thread.Post([=, dialogs = m_dialogs] {
        completed(Run(dialogs, {FOF_NOCONFIRMATION, {}, true}, [&](IFileOperation& operation) {
            const auto error = CheckRemovable(paths);
            return error ? error : ForEachItem(paths, [&](IShellItem* item) {
                return operation.DeleteItem(item, nullptr);
            });
        }));
    });
}

void FileOperationService::Undo(std::vector<UndoStep> steps, Completion completed)
{
    m_thread.Post([=, dialogs = m_dialogs] {
        completed(Run(dialogs, {RecycleFlags & ~FOF_NOCONFIRMATION}, [&](IFileOperation& operation) {
            for (const UndoStep& step : steps)
            {
                const auto item = FindShellItem(step.path);
                if (!item.HasValue())
                {
                    return std::optional{item.Error()};
                }
                if (step.kind == UndoStep::Kind::Recycle)
                {
                    THROW_IF_FAILED(operation.DeleteItem(item.Value().get(), nullptr));
                    continue;
                }
                const auto folder = FindShellItem(step.folder);
                if (!folder.HasValue())
                {
                    return std::optional{folder.Error()};
                }
                THROW_IF_FAILED(
                    operation.MoveItem(item.Value().get(), folder.Value().get(), step.name.c_str(), nullptr));
            }
            return std::optional<FileError>{};
        }));
    });
}

} // namespace slipway
