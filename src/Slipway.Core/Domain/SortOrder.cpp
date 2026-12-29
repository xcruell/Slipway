#include "Slipway.Core/Domain/SortOrder.h"

#include <algorithm>
#include <compare>
#include <string_view>
#include <tuple>

#include <Windows.h>
#include <Shlwapi.h>
#include <wil/result.h>

namespace slipway
{

namespace
{

const wchar_t* Extension(const FileItem& item)
{
    return item.isFolder ? L"" : PathFindExtensionW(item.name.c_str());
}

int CompareByKey(const FileItem& left, const FileItem& right, SortKey key)
{
    const auto compare = [](uint64_t a, uint64_t b) { return (a > b) - (a < b); };
    switch (key)
    {
    case SortKey::Name:
        return StrCmpLogicalW(left.name.c_str(), right.name.c_str());
    case SortKey::Modified:
        return compare(left.modified, right.modified);
    case SortKey::Type:
        return StrCmpLogicalW(Extension(left), Extension(right));
    case SortKey::Size:
        return compare(left.size, right.size);
    }
    FAIL_FAST();
}

} // namespace

SortOrder SortOrder::AfterClickOn(SortKey clicked) const noexcept
{
    return {clicked, key == clicked && !isDescending};
}

bool ComesBefore(const FileItem& left, const FileItem& right, SortOrder order)
{
    if (left.isFolder != right.isFolder)
    {
        return left.isFolder;
    }
    if (const int result = CompareByKey(left, right, order.key); result != 0)
    {
        return order.isDescending ? result > 0 : result < 0;
    }
    if (const int result = StrCmpLogicalW(left.name.c_str(), right.name.c_str()); result != 0)
    {
        return result < 0;
    }
    // Names that differ only in case can exist side by side.
    return std::tie(left.name, left.location) < std::tie(right.name, right.location);
}

void Sort(std::vector<FileItem>& items, SortOrder order)
{
    std::ranges::sort(items, [order](const FileItem& left, const FileItem& right) {
        return ComesBefore(left, right, order);
    });
}

} // namespace slipway
