#include "Slipway.Core/Platform/WindowsShell.h"

#include <Windows.h>
#include <shellapi.h>
#include <wil/result.h>

namespace slipway
{

void OpenWithWindows(const std::wstring& target)
{
    SHELLEXECUTEINFOW start{sizeof(start)};
    // The error goes to the caller instead of a message of Windows.
    start.fMask = SEE_MASK_FLAG_NO_UI | SEE_MASK_NOASYNC;
    start.lpFile = target.c_str();
    start.nShow = SW_SHOWNORMAL;
    THROW_IF_WIN32_BOOL_FALSE(ShellExecuteExW(&start));
}

} // namespace slipway
