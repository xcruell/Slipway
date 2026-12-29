#include "Slipway.Core/FileSystem/FileChoice.h"

#include <algorithm>
#include <utility>

#include "Slipway.Core/Domain/FolderPath.h"

namespace slipway
{

bool HasEnding(std::wstring_view name, std::span<const std::wstring> endings)
{
    return endings.empty() || std::ranges::any_of(endings, [&](const std::wstring& ending) {
               return name.size() >= ending.size() &&
                      IsSamePath(name.substr(name.size() - ending.size()), ending);
           });
}

std::vector<FileItem> ListChoices(std::vector<FileItem> items, bool withFiles,
                                  std::span<const std::wstring> endings, SortOrder order)
{
    std::erase_if(items, [&](const FileItem& item) {
        return item.isHidden || (!item.isFolder && (!withFiles || !HasEnding(item.name, endings)));
    });
    Sort(items, order);
    return items;
}

std::wstring WithEnding(std::wstring name, std::span<const std::wstring> endings)
{
    if (!HasEnding(name, endings))
    {
        name += endings.front();
    }
    return name;
}

const std::vector<std::wstring>& ImageEndings()
{
    static const std::vector<std::wstring> endings{L".png", L".ico",  L".jpg", L".jpeg", L".bmp",
                                                   L".gif", L".webp", L".tif", L".tiff"};
    return endings;
}

} // namespace slipway
