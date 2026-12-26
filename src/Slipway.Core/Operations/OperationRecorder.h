#pragma once

#include <set>
#include <string>

#include <Windows.h>
#include <ShObjIdl_core.h>
#include <wrl/implements.h>

#include "Slipway.Core/Operations/FileOperationService.h"

namespace slipway
{

// Listens to a running IFileOperation and notes what it changed. Only FileOperationService uses it.
class OperationRecorder
    : public Microsoft::WRL::RuntimeClass<Microsoft::WRL::RuntimeClassFlags<Microsoft::WRL::ClassicCom>,
                                          IFileOperationProgressSink>
{
public:
    // targetFolder is empty if the operation has none.
    // With areConflictsRefused, a file whose target exists stops the operation before Windows can ask.
    OperationRecorder(std::wstring targetFolder, bool isPermanentDeletionAllowed, bool areConflictsRefused);

    // Call once, after the operation has ended.
    [[nodiscard]] FileOperationOutcome TakeOutcome();

    IFACEMETHODIMP StartOperations() noexcept override;
    IFACEMETHODIMP FinishOperations(HRESULT result) noexcept override;
    IFACEMETHODIMP PreRenameItem(DWORD flags, IShellItem* item, PCWSTR newName) noexcept override;
    IFACEMETHODIMP PostRenameItem(DWORD flags, IShellItem* item, PCWSTR newName, HRESULT result,
                                  IShellItem* created) noexcept override;
    IFACEMETHODIMP PreMoveItem(DWORD flags, IShellItem* item, IShellItem* folder,
                               PCWSTR newName) noexcept override;
    IFACEMETHODIMP PostMoveItem(DWORD flags, IShellItem* item, IShellItem* folder, PCWSTR newName,
                                HRESULT result, IShellItem* created) noexcept override;
    IFACEMETHODIMP PreCopyItem(DWORD flags, IShellItem* item, IShellItem* folder,
                               PCWSTR newName) noexcept override;
    IFACEMETHODIMP PostCopyItem(DWORD flags, IShellItem* item, IShellItem* folder, PCWSTR newName,
                                HRESULT result, IShellItem* created) noexcept override;
    IFACEMETHODIMP PreDeleteItem(DWORD flags, IShellItem* item) noexcept override;
    IFACEMETHODIMP PostDeleteItem(DWORD flags, IShellItem* item, HRESULT result,
                                  IShellItem* created) noexcept override;
    IFACEMETHODIMP PreNewItem(DWORD flags, IShellItem* folder, PCWSTR newName) noexcept override;
    IFACEMETHODIMP PostNewItem(DWORD flags, IShellItem* folder, PCWSTR newName, PCWSTR templateName,
                               DWORD attributes, HRESULT result, IShellItem* created) noexcept override;
    IFACEMETHODIMP UpdateProgress(UINT total, UINT soFar) noexcept override;
    IFACEMETHODIMP ResetTimer() noexcept override;
    IFACEMETHODIMP PauseTimer() noexcept override;
    IFACEMETHODIMP ResumeTimer() noexcept override;

private:
    // Ignores upper and lower case, like Windows.
    struct PathOrder
    {
        bool operator()(const std::wstring& left, const std::wstring& right) const noexcept;
    };
    using PathSet = std::set<std::wstring, PathOrder>;

    // Remembers whether the target of the next change exists already. Returns an error to stop everything.
    [[nodiscard]] HRESULT NoteTarget(IShellItem* item, IShellItem* folder, PCWSTR newName);
    // Returns false if result is a failure, which is then part of the outcome.
    bool NoteResult(HRESULT result, IShellItem* item);
    void NoteCreated(const std::wstring& path);
    void NoteMoved(HRESULT result, IShellItem* item, IShellItem* created);

    std::wstring m_targetFolder;
    bool m_isPermanentDeletionAllowed;
    bool m_areConflictsRefused;
    // Paths that existed before the operation reached them.
    PathSet m_existingTargets;
    FileOperationOutcome m_outcome;
};

} // namespace slipway
