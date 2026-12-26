#include "Slipway.Core/Platform/PlatformCapabilities.h"

#include <Windows.h>
#include <wil/result.h>

namespace slipway
{

namespace
{
constexpr unsigned long FirstWindows11Build = 22000;
}

PlatformCapabilities PlatformCapabilities::Detect()
{
    // GetVersionEx reports a compatibility version that depends on the manifest. RtlGetVersion does not.
    using RtlGetVersionFunction = LONG(WINAPI*)(OSVERSIONINFOW*);

    const HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    THROW_LAST_ERROR_IF_NULL(ntdll);
    const auto rtlGetVersion = reinterpret_cast<RtlGetVersionFunction>(
        reinterpret_cast<void*>(GetProcAddress(ntdll, "RtlGetVersion")));
    THROW_LAST_ERROR_IF_NULL(rtlGetVersion);

    OSVERSIONINFOW version{};
    version.dwOSVersionInfoSize = sizeof(version);
    THROW_IF_NTSTATUS_FAILED(rtlGetVersion(&version));
    return PlatformCapabilities{version.dwBuildNumber};
}

PlatformCapabilities::PlatformCapabilities(unsigned long windowsBuild) noexcept : m_windowsBuild{windowsBuild}
{
}

bool PlatformCapabilities::CanHideSystemWindowBorder() const noexcept
{
    return m_windowsBuild >= FirstWindows11Build;
}

bool PlatformCapabilities::RoundsWindowCorners() const noexcept
{
    return m_windowsBuild >= FirstWindows11Build;
}

bool PlatformCapabilities::OffersDesktopPicture() const noexcept
{
    return m_windowsBuild >= FirstWindows11Build;
}

unsigned long PlatformCapabilities::WindowsBuild() const noexcept
{
    return m_windowsBuild;
}

} // namespace slipway
