#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace slipway
{

// What the user has chosen for a tab or a group of them. Empty means: as usual.
struct TabLook
{
    // 0xRRGGBB.
    std::optional<uint32_t> color;
    // One of LookSymbols.
    std::wstring symbol;
    // The name of an image in the IconStore, which counts more than the symbol.
    std::wstring image;

    [[nodiscard]] bool operator==(const TabLook&) const = default;
};

// Tabs that belong together lie side by side. A tab knows the number of its group.
struct TabGroup
{
    static constexpr int None = 0;

    // Above 0, and different for every group.
    int number{};
    std::wstring name;
    TabLook look;
    // Then only the active tab is visible.
    bool isCollapsed{};

    [[nodiscard]] bool operator==(const TabGroup&) const = default;
};

// Where a tab has to go when it changes to another group, or to none: behind the last tab of the new group,
// or behind the one that it leaves. groups contains the current group of every tab. The place counts without
// the tab itself, as TabList::Move expects it.
[[nodiscard]] size_t PlaceInGroup(const std::vector<int>& groups, size_t tab, int newGroup);

// Which group a tab belongs to after the user has dragged it to another place. groups contains the group of
// every tab in the new order, with the previous one for the dragged tab. Between two tabs of a group, it
// joins them. Away from the others of its group, it leaves them. The only tab of a group takes the group
// along.
[[nodiscard]] int GroupAfterDrag(const std::vector<int>& groups, size_t tab);

} // namespace slipway
