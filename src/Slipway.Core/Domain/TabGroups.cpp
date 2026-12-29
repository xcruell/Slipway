#include "Slipway.Core/Domain/TabGroups.h"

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

} // namespace slipway
