#include "Slipway.Core/Operations/FileOperationService.h"

#include <algorithm>
#include <iterator>
#include <map>
#include <set>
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
#include "Slipway.Core/Operations/ProgressRelay.h"
#include "Slipway.Core/Operations/TransferPlan.h"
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
    // Without it, Windows shows the progress.
    Microsoft::WRL::ComPtr<ProgressRelay> progress;
    // The user has agreed to replace files.
    bool isReplacing{};
};

// Null without a control. The bytes are those of the other parts of the same operation.
Microsoft::WRL::ComPtr<ProgressRelay> Follow(const std::shared_ptr<OperationControl>& control,
                                             uint64_t bytesBefore = 0, uint64_t bytesAfter = 0)
{
    if (!control)
    {
        return nullptr;
    }
    auto progress = Microsoft::WRL::Make<ProgressRelay>(control, bytesBefore, bytesAfter);
    THROW_IF_NULL_ALLOC(progress);
    return progress;
}

FileOperationOutcome Run(WindowsDialogs dialogs, const Options& options, const Preparation& prepare)
{
    const auto operation = wil::CoCreateInstance<IFileOperation>(CLSID_FileOperation, CLSCTX_ALL);
    DWORD flags = options.flags;
    if (dialogs == WindowsDialogs::Suppress)
    {
        flags |= FOF_NOERRORUI;
        // Would also keep the control from hearing anything.
        WI_SetFlagIf(flags, FOF_SILENT, !options.progress);
    }
    THROW_IF_FAILED(operation->SetOperationFlags(flags));
    if (auto error = prepare(*operation))
    {
        return {.error = std::move(error)};
    }

    if (options.progress)
    {
        if (options.progress->IsCancelled())
        {
            return {.wasCancelled = true};
        }
        THROW_IF_FAILED(operation->SetProgressDialog(options.progress.Get()));
    }
    const auto recorder =
        Microsoft::WRL::Make<OperationRecorder>(options.targetFolder, options.isPermanentDeletionAllowed,
                                                dialogs == WindowsDialogs::Suppress && !options.isReplacing &&
                                                    WI_IsFlagClear(options.flags, FOF_RENAMEONCOLLISION));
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
    // If the user cancels while Windows is still counting, it does nothing and reports a success.
    const bool isStopped = options.progress && options.progress->IsCancelled();
    if (isStopped || wasAborted || result == COPYENGINE_E_USER_CANCELLED ||
        result == HRESULT_FROM_WIN32(ERROR_CANCELLED))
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

std::vector<TransferItem> ItemsFor(const std::vector<std::wstring>& paths, const std::wstring& folder)
{
    std::vector<TransferItem> items;
    for (const std::wstring& path : paths)
    {
        items.push_back({path, folder, {}});
    }
    return items;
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

// Copies or moves entries to different places.
FileOperationOutcome Run(WindowsDialogs dialogs, const Options& options, TransferKind kind,
                         const std::vector<TransferItem>& items)
{
    return Run(dialogs, options, [&](IFileOperation& operation) -> std::optional<FileError> {
        std::vector<std::wstring> sources;
        std::ranges::transform(items, std::back_inserter(sources), &TransferItem::source);
        const auto entries = FindShellItems(sources);
        if (!entries.HasValue())
        {
            return entries.Error();
        }
        std::map<std::wstring, wil::com_ptr<IShellItem>, PathLess> folders;
        for (size_t index = 0; index < items.size(); ++index)
        {
            auto& folder = folders[items[index].folder];
            if (!folder)
            {
                const auto found = FindShellItem(items[index].folder);
                if (!found.HasValue())
                {
                    return found.Error();
                }
                folder = found.Value();
            }
            IShellItem* const entry = entries.Value()[index].get();
            const PCWSTR name = items[index].newName.empty() ? nullptr : items[index].newName.c_str();
            THROW_IF_FAILED(kind == TransferKind::Move
                                ? operation.MoveItem(entry, folder.get(), name, nullptr)
                                : operation.CopyItem(entry, folder.get(), name, nullptr));
        }
        return std::nullopt;
    });
}

// Adds what a further part of the same operation did.
void Append(FileOperationOutcome& outcome, FileOperationOutcome part)
{
    std::ranges::move(part.created, std::back_inserter(outcome.created));
    std::ranges::move(part.undo, std::back_inserter(outcome.undo));
    outcome.wasCancelled = part.wasCancelled;
    outcome.needsPermanentDeletion = part.needsPermanentDeletion;
    outcome.error = std::move(part.error);
}

// Moves the entries that the user wants to keep twice or to replace to where they belong. Those to skip are
// not part of the operation at all.
std::vector<TransferItem> Decide(TransferPlan& plan, const std::vector<ClashChoice>& choices)
{
    FAIL_FAST_IF(choices.size() != plan.clashes.size());
    std::set<std::wstring, PathLess> taken;
    for (const TransferItem& item : plan.items)
    {
        taken.insert(JoinPath(item.folder, NameIn(item.source)));
    }
    std::vector<TransferItem> replacing;
    for (size_t index = 0; index < choices.size(); ++index)
    {
        const NameClash& clash = plan.clashes[index];
        const std::wstring& target = clash.existing.path;
        const std::wstring name = NameIn(target);
        const std::wstring folder = target.substr(0, target.size() - name.size());
        if (choices[index] == ClashChoice::KeepBoth)
        {
            std::wstring free = FindFreeName(folder, name, clash.incoming.isFolder, taken);
            taken.insert(JoinPath(folder, free));
            plan.items.push_back({clash.incoming.path, folder, std::move(free)});
        }
        else if (choices[index] == ClashChoice::Replace)
        {
            FAIL_FAST_IF(!clash.canReplace);
            replacing.push_back({clash.incoming.path, folder, {}});
        }
    }
    return replacing;
}

FileOperationOutcome Perform(WindowsDialogs dialogs, TransferKind kind, TransferPlan plan,
                             const std::wstring& folder, const std::vector<ClashChoice>& choices,
                             const std::shared_ptr<OperationControl>& control)
{
    uint64_t replacedBytes = 0;
    for (size_t index = 0; index < choices.size(); ++index)
    {
        replacedBytes += choices[index] == ClashChoice::Replace ? plan.clashes[index].incoming.size : 0;
    }
    const std::vector<TransferItem> replacing = Decide(plan, choices);
    const auto progress = Follow(control, 0, replacedBytes);
    FileOperationOutcome outcome;
    const auto isStopped = [&] { return outcome.error || outcome.wasCancelled; };
    // If a name is in use by now, Windows asks.
    if (!plan.items.empty())
    {
        outcome = Run(dialogs, {.flags = CopyFlags, .targetFolder = folder, .progress = progress}, kind,
                      plan.items);
    }
    // On its own, because Windows can only replace without a question for a whole operation.
    if (!isStopped() && !replacing.empty())
    {
        Append(outcome, Run(dialogs,
                            {.flags = CopyFlags | FOF_NOCONFIRMATION,
                             .targetFolder = folder,
                             .progress = Follow(control, progress ? progress->AllBytes() : 0),
                             .isReplacing = true},
                            kind, replacing));
    }
    std::vector<TransferItem> emptied;
    for (const TransferItem& merged : plan.merged)
    {
        if (!isStopped())
        {
            outcome.created.push_back(JoinPath(folder, NameIn(merged.source)));
        }
        if (kind == TransferKind::Move && ContainsNoFiles(merged.source))
        {
            emptied.push_back(merged);
        }
    }
    // Windows then removes the empty folders that the moved files have left behind.
    if (!isStopped() && !emptied.empty())
    {
        Append(outcome, Run(dialogs, {.flags = CopyFlags}, kind, emptied));
    }
    return outcome;
}

// Does nothing if the folder exists. A missing drive is an error later.
std::optional<FileError> CreateMissing(WindowsDialogs dialogs, const std::wstring& folder)
{
    if (folder.empty() || IsRoot(folder) || PathExists(folder))
    {
        return std::nullopt;
    }
    const std::wstring name = NameIn(folder);
    const std::wstring parent = folder.substr(0, folder.size() - name.size() - 1);
    if (auto error = CreateMissing(dialogs, parent.ends_with(L':') ? parent + L'\\' : parent))
    {
        return error;
    }
    return Run(dialogs, {.flags = FOF_ALLOWUNDO},
               [&](IFileOperation& operation) {
                   return ForEachItem({parent + L'\\'}, [&](IShellItem* target) {
                       return operation.NewItem(target, FILE_ATTRIBUTE_DIRECTORY, name.c_str(), nullptr,
                                                nullptr);
                   });
               })
        .error;
}

// See FileOperationService::NestFolder.
FileOperationOutcome Nest(WindowsDialogs dialogs, const std::wstring& path,
                          const std::vector<std::wstring>& names)
{
    const std::wstring parent = path.substr(0, path.rfind(L'\\') + 1);
    std::wstring folder = parent;
    bool isPlaced = false;
    size_t next = 0;
    for (; next < names.size(); ++next)
    {
        const std::wstring entry = JoinPath(folder, names[next]);
        if (!PathExists(entry))
        {
            break;
        }
        if (WI_IsFlagClear(GetFileAttributesW(ToExtendedPath(entry).c_str()), FILE_ATTRIBUTE_DIRECTORY))
        {
            return {.error = FileError::FromWin32(ERROR_ALREADY_EXISTS, entry)};
        }
        isPlaced = isPlaced || IsSamePath(entry, path);
        folder = entry;
    }
    if (next == names.size())
    {
        return {.error = FileError::FromWin32(ERROR_ALREADY_EXISTS, folder)};
    }
    FileOperationOutcome outcome;
    if (!isPlaced)
    {
        outcome = Run(dialogs, {.flags = CopyFlags, .targetFolder = parent}, TransferKind::Move,
                      {{path, folder, names[next]}});
        if (outcome.error || outcome.wasCancelled)
        {
            return outcome;
        }
        folder = JoinPath(folder, names[next++]);
    }
    if (next < names.size())
    {
        const std::wstring first = JoinPath(folder, names[next]);
        for (; next < names.size(); ++next)
        {
            folder = JoinPath(folder, names[next]);
        }
        outcome.error = CreateMissing(dialogs, folder);
        if (PathExists(first))
        {
            // Before the folder that it lies in moves back.
            outcome.undo.insert(outcome.undo.begin(), {.kind = UndoStep::Kind::Recycle, .path = first});
        }
    }
    outcome.created = {JoinPath(parent, names.front())};
    return outcome;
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

// Windows looks for all entries before the operation begins. Those that only get their place during it need a
// further one. So do folders that something was just taken out of: Windows still holds them, and would wait
// for itself for minutes. resultOf returns where a change puts its entry.
template <typename Change>
std::vector<std::vector<Change>> SplitIntoRounds(const std::vector<Change>& changes,
                                                 std::wstring (*resultOf)(const Change& change))
{
    std::vector<std::vector<Change>> rounds;
    std::set<std::wstring, PathLess> results;
    std::set<std::wstring, PathLess> sources;
    for (const Change& change : changes)
    {
        const auto inside = sources.lower_bound(change.path + L'\\');
        if (rounds.empty() || results.contains(change.path) ||
            (inside != sources.end() && IsInside(*inside, change.path)))
        {
            rounds.emplace_back();
            results.clear();
            sources.clear();
        }
        rounds.back().push_back(change);
        sources.insert(change.path);
        results.insert(resultOf(change));
    }
    return rounds;
}

std::optional<FileError> CheckName(const std::wstring& name)
{
    return IsValidFileName(name)
               ? std::nullopt
               : std::optional{FileError{FileErrorKind::InvalidName, ERROR_INVALID_NAME, name}};
}

FileOperationOutcome RunRecycling(WindowsDialogs dialogs, const std::vector<std::wstring>& paths,
                                  const std::shared_ptr<OperationControl>& control)
{
    return Run(dialogs, {.flags = RecycleFlags, .progress = Follow(control)}, [&](IFileOperation& operation) {
        const auto error = CheckRemovable(paths);
        return error ? error : ForEachItem(paths, [&](IShellItem* item) {
            return operation.DeleteItem(item, nullptr);
        });
    });
}

// For operations that the user cancels while others are still running.
std::function<void()> CancelledBefore(FileOperationService::Completion completed)
{
    return [completed = std::move(completed)] { completed({.wasCancelled = true}); };
}

} // namespace

FileOperationService::FileOperationService(Threads threads, WindowsDialogs dialogs) noexcept
    : m_threads{threads}, m_dialogs{dialogs}
{
}

FileOperationService::FileOperationService(ShellThread& thread, WindowsDialogs dialogs) noexcept
    : FileOperationService{Threads{thread, thread, thread}, dialogs}
{
}

void FileOperationService::Copy(std::vector<std::wstring> paths, std::wstring folder, NameConflict conflict,
                                Completion completed, std::shared_ptr<OperationControl> control)
{
    PostOperation(m_threads.transfers, control, CancelledBefore(completed), [=, this] {
        if (conflict == NameConflict::Ask)
        {
            Transfer(TransferKind::Copy, paths, folder, completed, control);
            return;
        }
        completed(Run(
            m_dialogs,
            {.flags = CopyFlags | FOF_RENAMEONCOLLISION, .targetFolder = folder, .progress = Follow(control)},
            TransferKind::Copy, ItemsFor(paths, folder)));
    });
}

void FileOperationService::Move(std::vector<std::wstring> paths, std::wstring folder, Completion completed,
                                std::shared_ptr<OperationControl> control)
{
    PostOperation(m_threads.transfers, control, CancelledBefore(completed), [=, this] {
        if (auto error = CheckRemovable(paths))
        {
            completed({.error = std::move(error)});
            return;
        }
        Transfer(TransferKind::Move, paths, folder, completed, control);
    });
}

void FileOperationService::Transfer(TransferKind kind, std::vector<std::wstring> paths, std::wstring folder,
                                    Completion completed, std::shared_ptr<OperationControl> control)
{
    if (auto error = CheckTarget(paths, folder))
    {
        completed({.error = std::move(error)});
        return;
    }
    if (!control)
    {
        completed(
            Run(m_dialogs, {.flags = CopyFlags, .targetFolder = folder}, kind, ItemsFor(paths, folder)));
        return;
    }
    auto plan = PlanTransfer(paths, folder);
    if (!plan.HasValue())
    {
        completed({.error = plan.Error()});
        return;
    }
    if (plan.Value().clashes.empty())
    {
        completed(Perform(m_dialogs, kind, std::move(plan).Value(), folder, {}, control));
        return;
    }
    auto clashes = plan.Value().clashes;
    control->Ask(std::move(clashes),
                 [=, this, plan = std::move(plan).Value()](std::optional<std::vector<ClashChoice>> choices) {
                     if (!choices)
                     {
                         completed({.wasCancelled = true});
                         return;
                     }
                     PostOperation(m_threads.transfers, control, CancelledBefore(completed),
                                   [=, this, choices = std::move(*choices)] {
                                       completed(Perform(m_dialogs, kind, plan, folder, choices, control));
                                   });
                 });
}

void FileOperationService::Rename(std::vector<Renaming> renamings, Completion completed)
{
    m_threads.changes.Post([=, dialogs = m_dialogs] {
        const std::wstring& first = renamings.front().path;
        const std::wstring folder = first.substr(0, first.rfind(L'\\'));
        const auto rename = [&](const std::vector<Renaming>& round) {
            return Run(dialogs, {FOF_ALLOWUNDO, folder},
                       [&](IFileOperation& operation) -> std::optional<FileError> {
                           for (const Renaming& renaming : round)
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
                               THROW_IF_FAILED(operation.RenameItem(item.Value().get(),
                                                                    renaming.newName.c_str(), nullptr));
                           }
                           return std::nullopt;
                       });
        };
        FileOperationOutcome outcome;
        for (const auto& round : SplitIntoRounds<Renaming>(renamings, [](const Renaming& renaming) {
                 const std::wstring& path = renaming.path;
                 return path.substr(0, path.rfind(L'\\') + 1) + renaming.newName;
             }))
        {
            Append(outcome, rename(round));
            if (outcome.error || outcome.wasCancelled)
            {
                break;
            }
        }
        // An old name may be in use by another entry until that has its own old name again.
        std::ranges::reverse(outcome.undo);
        completed(std::move(outcome));
    });
}

void FileOperationService::CreateFolder(std::wstring folder, std::wstring name, Completion completed)
{
    m_threads.changes.Post([=, dialogs = m_dialogs] {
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

void FileOperationService::NestFolder(std::wstring path, std::vector<std::wstring> names,
                                      Completion completed)
{
    m_threads.changes.Post([=, dialogs = m_dialogs] {
        for (const std::wstring& name : names)
        {
            if (auto error = CheckName(name))
            {
                completed({.error = std::move(error)});
                return;
            }
        }
        if (auto error = CheckRemovable({path}))
        {
            completed({.error = std::move(error)});
            return;
        }
        completed(Nest(dialogs, path, names));
    });
}

void FileOperationService::CreateFile(std::wstring folder, std::wstring name, NewFileType type,
                                      Completion completed)
{
    m_threads.changes.Post([=, dialogs = m_dialogs] {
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
    m_threads.changes.Post([=, dialogs = m_dialogs] {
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

void FileOperationService::Recycle(std::vector<std::wstring> paths, Completion completed,
                                   std::shared_ptr<OperationControl> control)
{
    PostOperation(m_threads.removals, control, CancelledBefore(completed),
                  [=, dialogs = m_dialogs] { completed(RunRecycling(dialogs, paths, control)); });
}

void FileOperationService::TidyUp(std::vector<std::wstring> paths, Completion completed)
{
    PostOperation(m_threads.removals, nullptr, CancelledBefore(completed),
                  [=] { completed(RunRecycling(WindowsDialogs::Suppress, paths, nullptr)); });
}

FileOperationOutcome FileOperationService::RecycleNow(const std::vector<std::wstring>& paths) const
{
    return RunRecycling(m_dialogs, paths, nullptr);
}

void FileOperationService::DeletePermanently(std::vector<std::wstring> paths, Completion completed,
                                             std::shared_ptr<OperationControl> control)
{
    PostOperation(m_threads.removals, control, CancelledBefore(completed), [=, dialogs = m_dialogs] {
        completed(Run(
            dialogs,
            {.flags = FOF_NOCONFIRMATION, .isPermanentDeletionAllowed = true, .progress = Follow(control)},
            [&](IFileOperation& operation) {
                const auto error = CheckRemovable(paths);
                return error ? error : ForEachItem(paths, [&](IShellItem* item) {
                    return operation.DeleteItem(item, nullptr);
                });
            }));
    });
}

void FileOperationService::Undo(std::vector<UndoStep> steps, Completion completed,
                                std::shared_ptr<OperationControl> control)
{
    PostOperation(m_threads.removals, control, CancelledBefore(completed), [=, dialogs = m_dialogs] {
        for (const UndoStep& step : steps)
        {
            if (step.kind == UndoStep::Kind::MoveBack)
            {
                if (auto error = CreateMissing(dialogs, step.folder))
                {
                    completed({.error = std::move(error)});
                    return;
                }
            }
        }
        const auto undo = [&](const std::vector<UndoStep>& round) {
            return Run(dialogs, {.flags = RecycleFlags & ~FOF_NOCONFIRMATION, .progress = Follow(control)},
                       [&](IFileOperation& operation) {
                           for (const UndoStep& step : round)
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
                               THROW_IF_FAILED(operation.MoveItem(item.Value().get(), folder.Value().get(),
                                                                  step.name.c_str(), nullptr));
                           }
                           return std::optional<FileError>{};
                       });
        };
        FileOperationOutcome outcome;
        for (const auto& round : SplitIntoRounds<UndoStep>(steps, [](const UndoStep& step) {
                 return step.kind == UndoStep::Kind::MoveBack ? JoinPath(step.folder, step.name)
                                                              : std::wstring{};
             }))
        {
            Append(outcome, undo(round));
            if (outcome.error || outcome.wasCancelled || outcome.needsPermanentDeletion)
            {
                break;
            }
        }
        completed(std::move(outcome));
    });
}

} // namespace slipway
