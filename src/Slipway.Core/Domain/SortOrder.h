#pragma once

#include <vector>

#include "Slipway.Core/Domain/FileItem.h"

namespace slipway
{

enum class SortKey
{
    Name,
    Modified,
    Type,
    Size,
};

struct SortOrder
{
    SortKey key{SortKey::Name};
    bool isDescending{};

    // After a click on the heading for a key: a new one starts ascending, the present one turns around.
    [[nodiscard]] SortOrder AfterClickOn(SortKey clicked) const noexcept;

    [[nodiscard]] bool operator==(const SortOrder&) const = default;
};

// Folders always come first. Equal entries are ordered by name, with numbers in natural order (2 before 10).
[[nodiscard]] bool ComesBefore(const FileItem& left, const FileItem& right, SortOrder order);
void Sort(std::vector<FileItem>& items, SortOrder order);

} // namespace slipway
