#include "Slipway.Core/Domain/RecentPaths.h"

#include <algorithm>

#include <Windows.h>

namespace slipway
{

void RemovePath(std::vector<std::wstring>& paths, const std::wstring& path)
{
    std::erase_if(paths, [&](const std::wstring& entry) {
        return CompareStringOrdinal(entry.c_str(), -1, path.c_str(), -1, TRUE) == CSTR_EQUAL;
    });
}

void PutFirst(std::vector<std::wstring>& paths, const std::wstring& path, size_t limit)
{
    // A copy, because path may be one of them.
    const std::wstring added = path;
    RemovePath(paths, added);
    paths.insert(paths.begin(), added);
    paths.resize(std::min(paths.size(), limit));
}

} // namespace slipway
