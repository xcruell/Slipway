#include "Slipway.Core/Domain/TabGroups.h"

#include <algorithm>

namespace slipway
{

size_t PlaceInGroup(const std::vector<int>& groups, size_t tab, int newGroup)
{
    const int neighbors = newGroup == TabGroup::None ? groups[tab] : newGroup;
    if (neighbors == TabGroup::None)
    {
        return tab;
    }
    size_t place = tab;
    for (size_t index = 0; index < groups.size(); ++index)
    {
        if (index != tab && groups[index] == neighbors)
        {
            place = index < tab ? index + 1 : index;
        }
    }
    return place;
}

int GroupAfterDrag(const std::vector<int>& groups, size_t tab)
{
    const int before = tab > 0 ? groups[tab - 1] : TabGroup::None;
    const int behind = tab + 1 < groups.size() ? groups[tab + 1] : TabGroup::None;
    if (before == behind && before != TabGroup::None)
    {
        return before;
    }
    const int own = groups[tab];
    const bool isBesideOwn = before == own || behind == own;
    return isBesideOwn || std::ranges::count(groups, own) == 1 ? own : TabGroup::None;
}

} // namespace slipway
