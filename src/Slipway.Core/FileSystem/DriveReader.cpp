#include "Slipway.Core/FileSystem/DriveReader.h"

#include "Slipway.Core/Platform/KnownFolders.h"

#include <algorithm>
#include <filesystem>
#include <iterator>

#include <Windows.h>
#include <ShObjIdl_core.h>
#include <wil/com.h>
#include <wil/resource.h>
#include <wil/result.h>

namespace slipway
{

namespace
{

// Where a shortcut leads, without looking for the target. Empty if that is not a file path.
Result<std::wstring> ReadShortcut(const std::filesystem::path& shortcut)
{
    const auto link = wil::CoCreateInstance<IShellLinkW>(CLSID_ShellLink, CLSCTX_INPROC_SERVER);
    if (const HRESULT result = link.query<IPersistFile>()->Load(shortcut.c_str(), STGM_READ); FAILED(result))
    {
        return FileError::FromHresult(result, shortcut);
    }
    // Shortcuts cannot store longer paths.
    wchar_t path[MAX_PATH]{};
    // S_FALSE for targets such as FTP servers.
    THROW_IF_FAILED(link->GetPath(path, ARRAYSIZE(path), nullptr, SLGP_RAWPATH));
    return std::wstring{path};
}

} // namespace

DriveList ListNetworkLocations(const std::filesystem::path& folder)
{
    DriveList locations;
    if (!std::filesystem::exists(folder))
    {
        return locations;
    }
    // Windows stores every network location as a folder that contains a shortcut with this name.
    for (const auto& entry : std::filesystem::directory_iterator{folder})
    {
        const auto shortcut = entry.path() / L"target.lnk";
        if (!std::filesystem::exists(shortcut))
        {
            continue;
        }
        const auto target = ReadShortcut(shortcut);
        if (!target.HasValue())
        {
            // One damaged shortcut must not hide all other drives.
            if (!locations.error)
            {
                locations.error = target.Error();
            }
            continue;
        }
        std::wstring root = target.Value();
        if (root.starts_with(L"\\\\"))
        {
            if (!root.ends_with(L'\\'))
            {
                root += L'\\';
            }
            locations.drives.push_back({std::move(root), DriveKind::Network, entry.path().filename()});
        }
    }
    return locations;
}

DriveKind KindOfDrive(const std::wstring& root)
{
    return root.starts_with(L"\\\\") || GetDriveTypeW(root.c_str()) == DRIVE_REMOTE ? DriveKind::Network
                                                                                    : DriveKind::Local;
}

DriveList ListDrives(bool includesNetwork)
{
    const DWORD letters = GetLogicalDrives();
    THROW_LAST_ERROR_IF(letters == 0);
    std::vector<Drive> drives;
    for (int i = 0; i < 26; ++i)
    {
        if ((letters & (1u << i)) != 0)
        {
            std::wstring root{static_cast<wchar_t>(L'A' + i), L':', L'\\'};
            const DriveKind kind = KindOfDrive(root);
            if (includesNetwork || kind == DriveKind::Local)
            {
                drives.push_back({std::move(root), kind, {}});
            }
        }
    }
    if (!includesNetwork)
    {
        return {std::move(drives), std::nullopt};
    }
    DriveList locations = ListNetworkLocations(NetworkLocationsDirectory());
    std::ranges::move(locations.drives, std::back_inserter(drives));
    return {std::move(drives), std::move(locations.error)};
}

Result<DriveSpace> ReadDriveSpace(const Drive& drive)
{
    // Otherwise Windows may ask the user to insert a disk.
    DWORD previousMode = 0;
    THROW_IF_WIN32_BOOL_FALSE(SetThreadErrorMode(SEM_FAILCRITICALERRORS, &previousMode));
    const auto restoreMode = wil::scope_exit([&] { SetThreadErrorMode(previousMode, nullptr); });

    wchar_t label[MAX_PATH + 1]{};
    ULARGE_INTEGER available{};
    ULARGE_INTEGER total{};
    // Network locations have a name already, and may lead to a folder that is no volume.
    const bool needsLabel = drive.name.empty();
    if ((needsLabel && !GetVolumeInformationW(drive.root.c_str(), label, ARRAYSIZE(label), nullptr, nullptr,
                                              nullptr, nullptr, 0)) ||
        !GetDiskFreeSpaceExW(drive.root.c_str(), &available, &total, nullptr))
    {
        return FileError::FromWin32(GetLastError(), drive.root);
    }
    return DriveSpace{label, total.QuadPart, available.QuadPart};
}

} // namespace slipway
