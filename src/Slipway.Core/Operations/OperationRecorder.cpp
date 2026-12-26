#include "Slipway.Core/Operations/OperationRecorder.h"

#include <algorithm>
#include <utility>

#include <sherrors.h>
#include <wil/resource.h>
#include <wil/result.h>

#include "Slipway.Core/Domain/FolderPath.h"

namespace slipway
{

namespace
{

std::wstring PathOf(IShellItem* item)
{
    wil::unique_cotaskmem_string path;
    THROW_IF_FAILED(item->GetDisplayName(SIGDN_DESKTOPABSOLUTEPARSING, &path));
    return path.get();
}

std::wstring FolderOf(const std::wstring& path)
{
    std::wstring folder = path.substr(0, path.rfind(L'\\'));
    // "C:" alone means the current folder of the drive.
    return folder.ends_with(L':') ? folder + L'\\' : folder;
}

std::wstring Join(const std::wstring& folder, const std::wstring& name)
{
    return folder.ends_with(L'\\') ? folder + name : folder + L'\\' + name;
}

bool Exists(const std::wstring& path)
{
    return GetFileAttributesW(ToExtendedPath(path).c_str()) != INVALID_FILE_ATTRIBUTES;
}

bool IsFolder(const std::wstring& path)
{
    const DWORD attributes = GetFileAttributesW(ToExtendedPath(path).c_str());
    return attributes != INVALID_FILE_ATTRIBUTES && WI_IsFlagSet(attributes, FILE_ATTRIBUTE_DIRECTORY);
}

} // namespace

bool OperationRecorder::PathOrder::operator()(const std::wstring& left,
                                              const std::wstring& right) const noexcept
{
    return CompareStringOrdinal(left.c_str(), -1, right.c_str(), -1, TRUE) == CSTR_LESS_THAN;
}

OperationRecorder::OperationRecorder(std::wstring targetFolder, bool isPermanentDeletionAllowed,
                                     bool areConflictsRefused)
    : m_targetFolder{std::move(targetFolder)}, m_isPermanentDeletionAllowed{isPermanentDeletionAllowed},
      m_areConflictsRefused{areConflictsRefused}
{
}

FileOperationOutcome OperationRecorder::TakeOutcome()
{
    // Windows also reports the content of folders. Taking back the folder takes back everything inside.
    PathSet all;
    for (const UndoStep& step : m_outcome.undo)
    {
        all.insert(step.path);
    }
    std::erase_if(m_outcome.undo, [&all](const UndoStep& step) {
        for (size_t end = step.path.rfind(L'\\'); end != std::wstring::npos && end > 0;
             end = step.path.rfind(L'\\', end - 1))
        {
            if (all.contains(step.path.substr(0, end)))
            {
                return true;
            }
        }
        return false;
    });
    return std::move(m_outcome);
}

HRESULT OperationRecorder::NoteTarget(IShellItem* item, IShellItem* folder, PCWSTR newName)
{
    const std::wstring source = PathOf(item);
    const std::wstring name = newName && *newName ? newName : NameIn(source);
    const std::wstring target = Join(folder ? PathOf(folder) : FolderOf(source), name);
    // Changing only the case of a name finds the entry itself.
    if (!IsSamePath(source, target) && Exists(target))
    {
        m_existingTargets.insert(target);
        if (m_areConflictsRefused && !(IsFolder(source) && IsFolder(target)))
        {
            m_outcome.error = FileError::FromWin32(ERROR_ALREADY_EXISTS, target);
            return E_ABORT;
        }
    }
    return S_OK;
}

bool OperationRecorder::NoteResult(HRESULT result, IShellItem* item)
{
    if (result == COPYENGINE_E_USER_CANCELLED || result == HRESULT_FROM_WIN32(ERROR_CANCELLED))
    {
        m_outcome.wasCancelled = true;
        return false;
    }
    if (FAILED(result))
    {
        // The first error is the cause, the others usually follow from it.
        if (!m_outcome.error && !m_outcome.needsPermanentDeletion)
        {
            m_outcome.error = FileError::FromHresult(result, PathOf(item));
        }
        return false;
    }
    return result != COPYENGINE_S_USER_IGNORED;
}

void OperationRecorder::NoteCreated(const std::wstring& path)
{
    // Drives and shares end with a backslash, other folders do not.
    const auto withoutBackslash = [](std::wstring_view folder) {
        return folder.ends_with(L'\\') ? folder.substr(0, folder.size() - 1) : folder;
    };
    const std::wstring folder = FolderOf(path);
    if (IsSamePath(withoutBackslash(folder), withoutBackslash(m_targetFolder)))
    {
        m_outcome.created.push_back(path);
    }
}

void OperationRecorder::NoteMoved(HRESULT result, IShellItem* item, IShellItem* created)
{
    if (NoteResult(result, item) && created)
    {
        const std::wstring path = PathOf(created);
        const std::wstring source = PathOf(item);
        NoteCreated(path);
        if (!m_existingTargets.contains(path))
        {
            m_outcome.undo.push_back({UndoStep::Kind::MoveBack, path, FolderOf(source), NameIn(source)});
        }
    }
}

IFACEMETHODIMP OperationRecorder::PreRenameItem(DWORD, IShellItem* item, PCWSTR newName) noexcept
try
{
    return NoteTarget(item, nullptr, newName);
}
CATCH_RETURN();

IFACEMETHODIMP OperationRecorder::PostRenameItem(DWORD, IShellItem* item, PCWSTR, HRESULT result,
                                                 IShellItem* created) noexcept
try
{
    NoteMoved(result, item, created);
    return S_OK;
}
CATCH_RETURN();

IFACEMETHODIMP OperationRecorder::PreMoveItem(DWORD, IShellItem* item, IShellItem* folder,
                                              PCWSTR newName) noexcept
try
{
    return NoteTarget(item, folder, newName);
}
CATCH_RETURN();

IFACEMETHODIMP OperationRecorder::PostMoveItem(DWORD, IShellItem* item, IShellItem*, PCWSTR, HRESULT result,
                                               IShellItem* created) noexcept
try
{
    NoteMoved(result, item, created);
    return S_OK;
}
CATCH_RETURN();

IFACEMETHODIMP OperationRecorder::PreCopyItem(DWORD, IShellItem* item, IShellItem* folder,
                                              PCWSTR newName) noexcept
try
{
    return NoteTarget(item, folder, newName);
}
CATCH_RETURN();

IFACEMETHODIMP OperationRecorder::PostCopyItem(DWORD, IShellItem* item, IShellItem*, PCWSTR, HRESULT result,
                                               IShellItem* created) noexcept
try
{
    if (NoteResult(result, item) && created)
    {
        const std::wstring path = PathOf(created);
        NoteCreated(path);
        if (!m_existingTargets.contains(path))
        {
            m_outcome.undo.push_back({UndoStep::Kind::Recycle, path, {}, {}});
        }
    }
    return S_OK;
}
CATCH_RETURN();

IFACEMETHODIMP OperationRecorder::PreDeleteItem(DWORD flags, IShellItem*) noexcept
{
    if (m_isPermanentDeletionAllowed || WI_IsFlagSet(flags, TSF_DELETE_RECYCLE_IF_POSSIBLE))
    {
        return S_OK;
    }
    // Windows is about to delete for good. An error here stops the whole operation.
    m_outcome.needsPermanentDeletion = true;
    return E_ABORT;
}

IFACEMETHODIMP OperationRecorder::PostDeleteItem(DWORD, IShellItem* item, HRESULT result,
                                                 IShellItem* created) noexcept
try
{
    // Without a new entry in the recycle bin, the file is gone.
    if (NoteResult(result, item) && created)
    {
        const std::wstring source = PathOf(item);
        m_outcome.undo.push_back(
            {UndoStep::Kind::MoveBack, PathOf(created), FolderOf(source), NameIn(source)});
    }
    return S_OK;
}
CATCH_RETURN();

IFACEMETHODIMP OperationRecorder::PostNewItem(DWORD, IShellItem* folder, PCWSTR, PCWSTR, DWORD,
                                              HRESULT result, IShellItem* created) noexcept
try
{
    if (NoteResult(result, folder) && created)
    {
        const std::wstring path = PathOf(created);
        NoteCreated(path);
        m_outcome.undo.push_back({UndoStep::Kind::Recycle, path, {}, {}});
    }
    return S_OK;
}
CATCH_RETURN();

IFACEMETHODIMP OperationRecorder::PreNewItem(DWORD, IShellItem*, PCWSTR) noexcept
{
    return S_OK;
}

IFACEMETHODIMP OperationRecorder::StartOperations() noexcept
{
    return S_OK;
}

IFACEMETHODIMP OperationRecorder::FinishOperations(HRESULT) noexcept
{
    return S_OK;
}

IFACEMETHODIMP OperationRecorder::UpdateProgress(UINT, UINT) noexcept
{
    return S_OK;
}

IFACEMETHODIMP OperationRecorder::ResetTimer() noexcept
{
    return S_OK;
}

IFACEMETHODIMP OperationRecorder::PauseTimer() noexcept
{
    return S_OK;
}

IFACEMETHODIMP OperationRecorder::ResumeTimer() noexcept
{
    return S_OK;
}

} // namespace slipway
