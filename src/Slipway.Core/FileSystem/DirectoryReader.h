#pragma once

#include <optional>
#include <stop_token>
#include <vector>

#include "Slipway.Core/Domain/FileItem.h"
#include "Slipway.Core/Domain/FolderPath.h"

namespace slipway
{

struct OccupiedEntry
{
    std::wstring name;
    bool isFolder{};
    // False for links to other folders, and for folders that a cloud service would have to fetch first.
    bool canBeRead{};
    // What a file takes on the drive: less than its size if it is compressed, nothing if it is only in the
    // cloud. 0 for folders.
    uint64_t bytes{};
};

// Reads the entries of a folder, unsorted and including hidden ones. Those of a server are its shares.
class DirectoryReader
{
public:
    // Blocks, for unreachable network drives even for many seconds. Never call it on the UI thread.
    // Returns nothing if the caller requested to stop.
    [[nodiscard]] std::optional<Result<std::vector<FileItem>>> Read(const FolderPath& folder,
                                                                    std::stop_token stop) const;
    // The same entries, with the space they take. Not for servers. Blocks and stops like Read.
    [[nodiscard]] std::optional<Result<std::vector<OccupiedEntry>>> ReadOccupied(const FolderPath& folder,
                                                                                 std::stop_token stop) const;
    // One file or folder. Not for drives and shares, which are no entries of a folder.
    [[nodiscard]] Result<FileItem> ReadEntry(const std::wstring& path) const;
};

} // namespace slipway
