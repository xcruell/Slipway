#pragma once

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "Slipway.Core/Domain/FileError.h"
#include "Slipway.Core/Platform/ShellThread.h"
#include "Slipway.Core/Domain/NewFileType.h"
#include "Slipway.Core/Operations/OperationControl.h"

namespace slipway
{

enum class NameConflict
{
    // The control asks before anything changes. Without one, Windows asks.
    Ask,
    // The new entry gets another name, such as "Text - Copy.txt".
    KeepBoth,
};

struct UndoStep
{
    enum class Kind
    {
        // path did not exist before. It goes to the recycle bin, never away for good.
        Recycle,
        // path returns to folder and gets its old name. path may lie in the recycle bin.
        MoveBack,
    };

    Kind kind{};
    std::wstring path;
    std::wstring folder;
    std::wstring name;
};

struct FileOperationOutcome
{
    // Entries that now exist directly in the target folder because of the operation.
    std::vector<std::wstring> created;
    // Empty if nothing can be taken back. Replaced files and merged folders are not included, because taking
    // those back would remove something that existed before.
    std::vector<UndoStep> undo;
    bool wasCancelled{};
    // There is no recycle bin for these files. Nothing was deleted.
    bool needsPermanentDeletion{};
    std::optional<FileError> error;
};

struct NewLink
{
    std::wstring target;
    // With the extension .lnk.
    std::wstring name;
};

struct Renaming
{
    std::wstring path;
    std::wstring newName;
};

enum class TransferKind
{
    Copy,
    Move,
};

enum class WindowsDialogs
{
    // Errors and missing rights. Progress and name conflicts only without a control.
    Show,
    // For automatic tests: whatever would need a question fails instead.
    Suppress,
};

// The only place that changes files. With a control, the program shows the progress itself.
class FileOperationService
{
public:
    using Completion = std::function<void(FileOperationOutcome)>;

    // Operations on the same thread run one after another. With several of them, nobody has to wait with a
    // new name until a large copy is done.
    struct Threads
    {
        // Copying and moving.
        ShellThread& transfers;
        // Deleting, and undoing whatever it was.
        ShellThread& removals;
        // Creating and renaming.
        ShellThread& changes;
    };

    FileOperationService(Threads threads, WindowsDialogs dialogs) noexcept;
    // For programs that hardly change files.
    FileOperationService(ShellThread& thread, WindowsDialogs dialogs) noexcept;

    void Copy(std::vector<std::wstring> paths, std::wstring folder, NameConflict conflict,
              Completion completed, std::shared_ptr<OperationControl> control = {});
    void Move(std::vector<std::wstring> paths, std::wstring folder, Completion completed,
              std::shared_ptr<OperationControl> control = {});
    // All entries have to lie in the same folder. They get their names in this order. One may appear a second
    // time with its new path, so that entries can exchange their names.
    void Rename(std::vector<Renaming> renamings, Completion completed);
    // Chooses another name if this one is taken.
    void CreateFolder(std::wstring folder, std::wstring name, Completion completed);
    // Turns the folder into the ones with these names, each within the one before and the first beside it. It
    // becomes the first that does not exist yet. Those that exist are used, but at least one has to be new.
    void NestFolder(std::wstring path, std::vector<std::wstring> names, Completion completed);
    // Empty, or like the type says. Chooses another name if this one is taken.
    void CreateFile(std::wstring folder, std::wstring name, NewFileType type, Completion completed);
    // Shortcuts. Each gets another name if its name is taken.
    void CreateLinks(std::wstring folder, std::vector<NewLink> links, Completion completed);
    void Recycle(std::vector<std::wstring> paths, Completion completed,
                 std::shared_ptr<OperationControl> control = {});
    // For files that only the program itself knows. Windows asks nothing: it would offer administrator rights
    // for files that somebody, such as a virus scanner, is just reading. They then stay.
    void TidyUp(std::vector<std::wstring> paths, Completion completed);
    // At once, for other work on the same thread that has to tidy up. The program may be about to end, which
    // discards what waits.
    [[nodiscard]] FileOperationOutcome RecycleNow(const std::vector<std::wstring>& paths) const;
    // Without recycle bin and without a question. The user must have agreed before.
    void DeletePermanently(std::vector<std::wstring> paths, Completion completed,
                           std::shared_ptr<OperationControl> control = {});
    // Creates folders again that are missing by now.
    void Undo(std::vector<UndoStep> steps, Completion completed,
              std::shared_ptr<OperationControl> control = {});

private:
    // Runs on the thread for transfers. Plans the operation and asks about names that are in use, unless
    // nobody can answer.
    void Transfer(TransferKind kind, std::vector<std::wstring> paths, std::wstring folder,
                  Completion completed, std::shared_ptr<OperationControl> control);

    Threads m_threads;
    WindowsDialogs m_dialogs;
};

} // namespace slipway
