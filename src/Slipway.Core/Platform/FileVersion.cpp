#include "Slipway.Core/Platform/FileVersion.h"

#include <vector>

#include <Windows.h>

#pragma comment(lib, "version.lib")

namespace slipway
{

std::optional<VersionNumber> VersionOf(const std::filesystem::path& program)
{
    const DWORD size = GetFileVersionInfoSizeW(program.c_str(), nullptr);
    std::vector<uint8_t> information(size);
    void* found = nullptr;
    UINT length = 0;
    if (size == 0 || !GetFileVersionInfoW(program.c_str(), 0, size, information.data()) ||
        !VerQueryValueW(information.data(), L"\\", &found, &length) || length < sizeof(VS_FIXEDFILEINFO))
    {
        return std::nullopt;
    }
    const auto& version = *static_cast<const VS_FIXEDFILEINFO*>(found);
    return VersionNumber{HIWORD(version.dwProductVersionMS), LOWORD(version.dwProductVersionMS),
                         HIWORD(version.dwProductVersionLS)};
}

} // namespace slipway
