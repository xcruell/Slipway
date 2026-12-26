#include "Slipway.Core/Shell/FileChooser.h"

#include <Windows.h>
#include <ShObjIdl_core.h>
#include <wil/com.h>
#include <wil/resource.h>
#include <wil/result.h>

#include "Slipway.Core/Language/Language.h"

namespace slipway
{

namespace
{

// Empty if the user cancels.
std::wstring Ask(ChoiceKind kind, HWND owner)
{
    const auto dialog = wil::CoCreateInstance<IFileOpenDialog>(CLSID_FileOpenDialog);
    FILEOPENDIALOGOPTIONS options{};
    THROW_IF_FAILED(dialog->GetOptions(&options));
    // Without FOS_NODEREFERENCELINKS, the target of a shortcut would lose its icon and its parameters.
    options |= FOS_FORCEFILESYSTEM | FOS_NOCHANGEDIR | FOS_DONTADDTORECENT;
    options |= kind == ChoiceKind::Folder ? FOS_PICKFOLDERS : 0u;
    options |= kind == ChoiceKind::AnyFile ? FOS_NODEREFERENCELINKS : 0u;
    THROW_IF_FAILED(dialog->SetOptions(options));
    if (kind == ChoiceKind::Image)
    {
        const COMDLG_FILTERSPEC images{CurrentTexts().pictures(),
                                       L"*.png;*.ico;*.jpg;*.jpeg;*.bmp;*.gif;*.webp;*.tif;*.tiff"};
        THROW_IF_FAILED(dialog->SetFileTypes(1, &images));
    }
    const HRESULT result = dialog->Show(owner);
    if (result == HRESULT_FROM_WIN32(ERROR_CANCELLED))
    {
        return {};
    }
    THROW_IF_FAILED(result);
    wil::com_ptr<IShellItem> item;
    wil::unique_cotaskmem_string path;
    THROW_IF_FAILED(dialog->GetResult(&item));
    THROW_IF_FAILED(item->GetDisplayName(SIGDN_FILESYSPATH, &path));
    return path.get();
}

} // namespace

FileChooser::FileChooser(ShellThread& thread) noexcept : m_thread{thread} {}

void FileChooser::Choose(ChoiceKind kind, std::function<void(std::wstring path)> completed) const
{
    m_thread.Post([kind, owner = GetActiveWindow(), completed = std::move(completed)] {
        if (std::wstring path = Ask(kind, owner); !path.empty())
        {
            completed(std::move(path));
        }
    });
}

} // namespace slipway
