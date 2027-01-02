#include "Slipway.Core/Platform/ProgramEnd.h"

#include <string>

#include <Windows.h>
#include <wil/resource.h>
#include <wil/result.h>
#include <wil/stl.h>
#include <wil/win32_helpers.h>

#include "Slipway.Core/Domain/FolderPath.h"
#include "Slipway.Core/Platform/ProgramStart.h"
#include "Slipway.Core/Platform/StandbyProcess.h"

namespace slipway
{

namespace
{

// A program that closes its last window may start a new waiting process at that moment.
constexpr std::chrono::milliseconds LookAgainAfter{250};

bool Runs(HWND window, const std::filesystem::path& program)
{
    DWORD processId = 0;
    if (GetWindowThreadProcessId(window, &processId) == 0 || processId == GetCurrentProcessId())
    {
        return false;
    }
    const wil::unique_process_handle process{
        OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, processId)};
    std::wstring path;
    // Fails for windows of other users and of the system, which are never ours.
    return process && SUCCEEDED(wil::QueryFullProcessImageNameW(process.get(), 0, path)) &&
           IsSamePath(path, program.wstring());
}

// Windows calls it for every window. Exceptions must not leave it.
BOOL CALLBACK CloseWindowOf(HWND window, LPARAM program) noexcept
try
{
    // Windows that belong to another one close with it.
    if (IsWindowVisible(window) && !GetWindow(window, GW_OWNER) &&
        Runs(window, *reinterpret_cast<const std::filesystem::path*>(program)))
    {
        // In front, because it may have a question. Without the right to do that, only its button flashes.
        static_cast<void>(SetForegroundWindow(window));
        // Fails if the program runs as administrator. It then stays open, which the caller notices.
        static_cast<void>(PostMessageW(window, WM_CLOSE, 0, 0));
    }
    return TRUE;
}
catch (...)
{
    SetLastError(wil::ResultFromCaughtException());
    return FALSE;
}

} // namespace

void CloseProgram(const ProgramIdentity& identity, const std::filesystem::path& program,
                  std::chrono::milliseconds limit)
{
    const auto end = std::chrono::steady_clock::now() + limit;
    THROW_IF_WIN32_BOOL_FALSE(EnumWindows(&CloseWindowOf, reinterpret_cast<LPARAM>(&program)));
    while (IsRunningElsewhere(program) && std::chrono::steady_clock::now() < end)
    {
        StandbyProcess::End(identity);
        WaitForProgram(program, LookAgainAfter);
    }
}

} // namespace slipway
