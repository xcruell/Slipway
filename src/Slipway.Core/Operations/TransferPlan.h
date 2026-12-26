#pragma once

#include <set>
#include <string>
#include <vector>

#include "Slipway.Core/Domain/FolderPath.h"
#include "Slipway.Core/Domain/Result.h"
#include "Slipway.Core/Operations/OperationControl.h"

namespace slipway
{

struct TransferItem
{
    std::wstring source;
    std::wstring folder;
    // Empty to keep the name.
    std::wstring newName;
};

// What copying or moving would do, found out before anything changes. Windows itself could only ask in the
// middle of the operation.
struct TransferPlan
{
    // Entries whose place is free.
    std::vector<TransferItem> items;
    std::vector<NameClash> clashes;
    // The given folders that exist in both places. Their content is part of the lists above.
    std::vector<TransferItem> merged;
};

// Only looks into folders that exist in both places. Never opens a file.
[[nodiscard]] Result<TransferPlan> PlanTransfer(const std::vector<std::wstring>& paths,
                                                const std::wstring& folder);

// A name that is still free in the folder, such as "Text (2).txt". taken are the paths that others will get.
[[nodiscard]] std::wstring FindFreeName(const std::wstring& folder, const std::wstring& name, bool isFolder,
                                        const std::set<std::wstring, PathLess>& taken);

[[nodiscard]] std::wstring JoinPath(const std::wstring& folder, std::wstring_view name);

[[nodiscard]] bool PathExists(const std::wstring& path);

// Whether there is nothing but folders inside. If that cannot be found out, the answer is no.
[[nodiscard]] bool ContainsNoFiles(const std::wstring& folder);

} // namespace slipway
