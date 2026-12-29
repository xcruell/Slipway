#include "Slipway.Core/Updates/StartOptions.h"

#include <cwchar>
#include <format>
#include <string_view>

#include <Windows.h>
#include <shellapi.h>
#include <wil/resource.h>
#include <wil/result.h>

namespace slipway
{

namespace
{

constexpr std::wstring_view InstallName = L"--install-update";
constexpr std::wstring_view InstallSilentlyName = L"--install-update-silently";
constexpr std::wstring_view InstalledName = L"--updated";
constexpr std::wstring_view InstalledSilentlyName = L"--updated-silently";
constexpr std::wstring_view StandbyName = L"--standby";
constexpr std::wstring_view SkipStandbyName = L"--skip-standby";

} // namespace

StartOptions StartOptions::Parse(const wchar_t* commandLine)
{
    int count = 0;
    const wil::unique_hlocal_ptr<PWSTR[]> arguments{CommandLineToArgvW(commandLine, &count)};
    THROW_LAST_ERROR_IF_NULL(arguments);

    StartOptions options;
    const std::wstring_view name = count > 1 ? arguments[1] : L"";
    if (count == 4 && (name == InstallName || name == InstallSilentlyName))
    {
        options.opensWindow = name == InstallName;
        options.installation = Installation{arguments[2], std::wcstoul(arguments[3], nullptr, 10)};
    }
    else if (count == 3 && (name == InstalledName || name == InstalledSilentlyName))
    {
        options.opensWindow = name == InstalledName;
        options.finishedInstaller = std::wcstoul(arguments[2], nullptr, 10);
    }
    else if (count == 2)
    {
        options.isStandby = name == StandbyName;
        options.skipsStandby = name == SkipStandbyName;
    }
    return options;
}

std::wstring StartOptions::Arguments() const
{
    if (installation)
    {
        // Ends with a file name, so no backslash can swallow the closing quotation mark.
        return std::format(L"{} \"{}\" {}", opensWindow ? InstallName : InstallSilentlyName,
                           installation->program.wstring(), installation->processId);
    }
    if (isStandby || skipsStandby)
    {
        return std::wstring{isStandby ? StandbyName : SkipStandbyName};
    }
    return finishedInstaller ? std::format(L"{} {}", opensWindow ? InstalledName : InstalledSilentlyName,
                                           *finishedInstaller)
                             : std::wstring{};
}

} // namespace slipway
