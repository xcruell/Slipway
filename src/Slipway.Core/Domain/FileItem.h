#pragma once

#include <cstdint>
#include <string>

namespace slipway
{

// One entry of a folder, as reported by the folder itself. Creating it never opens the file.
struct FileItem
{
    std::wstring name;
    // The folder of the entry, relative to the one that is shown. Empty for that one itself, so only entries
    // that were found in its subfolders have a location.
    std::wstring location;
    bool isFolder{};
    bool isHidden{};
    // Belongs to Windows, which hides it even from those who want to see hidden files.
    bool isProtected{};
    // False for cloud files that exist only as a placeholder. Reading their content would download them.
    bool isContentLocal{true};
    // A junction or symbolic link to another place.
    bool isLink{};
    // 0 for folders.
    uint64_t size{};
    // FILETIME: 100 ns steps since 1601, UTC. 0 if unknown, as for the shares of a server.
    uint64_t modified{};

    // Location and name.
    [[nodiscard]] std::wstring RelativePath() const
    {
        return location.empty() ? name : location + L'\\' + name;
    }

    [[nodiscard]] bool operator==(const FileItem&) const = default;
};

} // namespace slipway
