#include "Slipway.Core/Platform/ProgramRegistration.h"

#include <Windows.h>
#include <wil/registry.h>
#include <wil/result.h>

namespace slipway
{

namespace
{

std::wstring KeyOf(const ProgramIdentity& program)
{
    return LR"(Software\Microsoft\Windows\CurrentVersion\App Paths\)" + ProgramFileName(program);
}

} // namespace

bool IsRegistered(const ProgramIdentity& program, const std::filesystem::path& file)
{
    return FindRegistered(program) == file;
}

std::optional<std::filesystem::path> FindRegistered(const ProgramIdentity& program)
{
    return wil::reg::try_get_value_string(HKEY_CURRENT_USER, KeyOf(program).c_str(), nullptr);
}

void Register(const ProgramIdentity& program, const std::filesystem::path& file)
{
    wil::reg::set_value_string(HKEY_CURRENT_USER, KeyOf(program).c_str(), nullptr, file.c_str());
}

void Unregister(const ProgramIdentity& program)
{
    const LSTATUS status = RegDeleteKeyW(HKEY_CURRENT_USER, KeyOf(program).c_str());
    if (status != ERROR_FILE_NOT_FOUND)
    {
        THROW_IF_WIN32_ERROR(status);
    }
}

} // namespace slipway
