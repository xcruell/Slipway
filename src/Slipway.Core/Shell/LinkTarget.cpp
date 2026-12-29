#include "Slipway.Core/Shell/LinkTarget.h"

#include <Windows.h>
#include <ShObjIdl_core.h>
#include <wil/resource.h>

// Defines the keys that propkey.h only declares. Has to come after everything above.
#include <initguid.h>

#include <propkey.h>

#include "Slipway.Core/Domain/FolderPath.h"
#include "Slipway.Core/Shell/ShellItems.h"

namespace slipway
{

Result<std::wstring> FindLinkTarget(const std::wstring& link)
{
    const auto item = FindShellItem(link);
    if (!item.HasValue())
    {
        return item.Error();
    }
    wil::unique_cotaskmem_string text;
    const HRESULT result = item.Value().query<IShellItem2>()->GetString(PKEY_Link_TargetParsingPath, &text);
    if (FAILED(result))
    {
        return FileError::FromHresult(result, link);
    }
    std::wstring target = text.get();
    // Not IShellLink::Resolve, which searches the whole drive for a missing file.
    if (GetFileAttributesW(ToExtendedPath(target).c_str()) == INVALID_FILE_ATTRIBUTES)
    {
        return FileError::FromWin32(GetLastError(), std::move(target));
    }
    return target;
}

} // namespace slipway
