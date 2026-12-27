#include "Slipway.Core/Platform/FileStamp.h"

#include <wil/resource.h>

#include "Slipway.Core/Domain/FolderPath.h"

namespace slipway
{

Result<FileStamp> StampOf(HANDLE file, const std::wstring& path)
{
    FILE_BASIC_INFO basic{};
    FILE_STANDARD_INFO standard{};
    if (!GetFileInformationByHandleEx(file, FileBasicInfo, &basic, sizeof(basic)) ||
        !GetFileInformationByHandleEx(file, FileStandardInfo, &standard, sizeof(standard)))
    {
        return FileError::FromWin32(GetLastError(), path);
    }
    return FileStamp{static_cast<uint64_t>(standard.EndOfFile.QuadPart), basic.LastWriteTime.QuadPart};
}

Result<FileStamp> StampOf(const std::wstring& path)
{
    const wil::unique_hfile file{CreateFileW(ToExtendedPath(path).c_str(), FILE_READ_ATTRIBUTES,
                                             FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                                             OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr)};
    if (!file)
    {
        return FileError::FromWin32(GetLastError(), path);
    }
    return StampOf(file.get(), path);
}

} // namespace slipway
