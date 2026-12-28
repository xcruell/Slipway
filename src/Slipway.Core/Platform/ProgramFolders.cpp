#include "Slipway.Core/Platform/ProgramFolders.h"

#include <string>

#include <Windows.h>
#include <ShlObj.h>
#include <wil/resource.h>
#include <wil/result.h>
#include <wil/stl.h>
#include <wil/win32_helpers.h>

namespace slipway
{

namespace
{

std::filesystem::path FolderOfUser(REFKNOWNFOLDERID id)
{
    wil::unique_cotaskmem_string path;
    // Without a check whether it exists: it may lie on a slow network drive.
    THROW_IF_FAILED(SHGetKnownFolderPath(id, KF_FLAG_DONT_VERIFY, nullptr, &path));
    return path.get();
}

} // namespace

std::filesystem::path LocalDataDirectory(const ProgramIdentity& program)
{
    return FolderOfUser(FOLDERID_LocalAppData) / program.name;
}

std::filesystem::path LogDirectory(const ProgramIdentity& program)
{
    return LocalDataDirectory(program) / L"logs";
}

std::filesystem::path UpdateDirectory(const ProgramIdentity& program)
{
    return LocalDataDirectory(program) / L"updates";
}

std::filesystem::path InstalledProgramDirectory(const ProgramIdentity& program)
{
    return FolderOfUser(FOLDERID_UserProgramFiles) / program.name;
}

std::filesystem::path OldVersionsDirectory(const ProgramIdentity& program)
{
    return LocalDataDirectory(program) / L"program";
}

std::filesystem::path SettingsFilePath(const ProgramIdentity& program)
{
    return FolderOfUser(FOLDERID_RoamingAppData) / program.name / L"settings.json";
}

std::filesystem::path ProgramDirectory()
{
    return std::filesystem::path{wil::GetModuleFileNameW<std::wstring>()}.parent_path();
}

std::wstring ProgramFileName(const ProgramIdentity& program)
{
    return std::wstring{program.name} + L".exe";
}

std::filesystem::path StartedProgram(const ProgramIdentity& program)
{
    const std::wstring name = ProgramFileName(program);
    const std::filesystem::path folder = ProgramDirectory();
    const std::filesystem::path launcher = folder.parent_path() / name;
    return folder.filename() == AppFolderName && std::filesystem::exists(launcher) ? launcher : folder / name;
}

} // namespace slipway
