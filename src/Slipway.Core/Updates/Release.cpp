#include "Slipway.Core/Updates/Release.h"

#include <algorithm>
#include <format>

#include <Windows.h>
#include <winhttp.h>

#include "Slipway.Core/Platform/Json.h"

namespace slipway
{

namespace
{

constexpr std::wstring_view ChecksumType = L"sha256:";
constexpr size_t ChecksumLength = 64;
// Far more than any of the programs needs. Protects against filling the drive.
constexpr double MaximumSize = 1024.0 * 1024 * 1024;

} // namespace

Result<Release> ParseRelease(const ProgramIdentity& program, std::string_view reply)
{
    const auto unexpected = FileError::FromWin32(ERROR_WINHTTP_INVALID_SERVER_RESPONSE, {});
    const JsonObject release = ParseJsonObject(reply);
    if (!release)
    {
        return unexpected;
    }
    const auto version = VersionNumber::Parse(ReadText(release.get(), L"tag_name"));
    if (!version)
    {
        return unexpected;
    }
    // The name comes from the version of the program inside, so a wrong tag is noticed here.
    std::wstring fileName = std::format(L"{}-{}-x64.zip", program.name, version->Text());
    // GitHub allows no spaces there, so ProgramPackage.ps1 leaves them out.
    std::ranges::replace(fileName, L' ', L'-');
    // Nothing is ever downloaded from anywhere else.
    const std::wstring address = std::format(L"https://github.com/{}/releases/download/", program.repository);
    for (const JsonObject& file : ReadObjects(release.get(), L"assets"))
    {
        if (ReadText(file.get(), L"name") != fileName)
        {
            continue;
        }
        const std::wstring url = ReadText(file.get(), L"browser_download_url");
        const double size = ReadNumber(file.get(), L"size").value_or(0);
        const std::wstring checksum = ReadText(file.get(), L"digest");
        if (!url.starts_with(address) || size < 1 || size > MaximumSize ||
            !checksum.starts_with(ChecksumType) || checksum.size() != ChecksumType.size() + ChecksumLength)
        {
            return unexpected;
        }
        return Release{*version, url, static_cast<uint64_t>(size), checksum.substr(ChecksumType.size())};
    }
    return unexpected;
}

} // namespace slipway
