#include "Slipway.Core/Themes/ShippedBackgrounds.h"

#include <algorithm>
#include <string_view>

#include <Windows.h>
#include <shlwapi.h>
#include <wil/result.h>

#include "Slipway.Core/Platform/ProgramFolders.h"

namespace slipway
{

namespace
{

// No path can begin like this.
constexpr std::wstring_view Prefix = L"shipped:";

} // namespace

std::filesystem::path BackgroundDirectory()
{
    return ProgramDirectory() / L"backgrounds";
}

std::vector<ShippedBackground> FindShippedBackgrounds(const std::filesystem::path& folder)
{
    std::vector<ShippedBackground> images;
    std::error_code error;
    for (std::filesystem::directory_iterator entry{folder, error}, end; !error && entry != end;
         entry.increment(error))
    {
        const std::filesystem::path& path = entry->path();
        images.push_back({path.stem().wstring(), path, std::wstring{Prefix} + path.filename().wstring()});
    }
    THROW_HR_IF(HRESULT_FROM_WIN32(error.value()), error && error != std::errc::no_such_file_or_directory);
    std::ranges::sort(images, [](const ShippedBackground& left, const ShippedBackground& right) {
        return StrCmpLogicalW(left.name.c_str(), right.name.c_str()) < 0;
    });
    return images;
}

std::filesystem::path ResolveBackground(const std::wstring& setting, const std::filesystem::path& folder)
{
    if (!setting.starts_with(Prefix))
    {
        return setting;
    }
    // Only the name counts, so that nothing outside of the folder is used.
    return folder / std::filesystem::path{setting.substr(Prefix.size())}.filename();
}

} // namespace slipway
