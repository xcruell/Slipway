#include "Slipway.Core/Settings/CustomShortcut.h"

#include <Windows.h>

namespace slipway
{

bool CanBeShortcut(const KeyCombination& keys) noexcept
{
    constexpr uint32_t HighestKey = 0xFE;
    switch (keys.key)
    {
    case 0:
    case VK_SHIFT:
    case VK_CONTROL:
    case VK_MENU:
    case VK_LSHIFT:
    case VK_RSHIFT:
    case VK_LCONTROL:
    case VK_RCONTROL:
    case VK_LMENU:
    case VK_RMENU:
    case VK_LWIN:
    case VK_RWIN:
    case VK_CAPITAL:
    case VK_NUMLOCK:
    case VK_ESCAPE:
        return false;
    }
    constexpr uint32_t Known = KeyCombination::Control | KeyCombination::Alt | KeyCombination::Shift;
    if (keys.key > HighestKey || (keys.modifiers & ~Known) != 0)
    {
        return false;
    }
    const bool hasControl = (keys.modifiers & KeyCombination::Control) != 0;
    const bool hasAlt = (keys.modifiers & KeyCombination::Alt) != 0;
    if (hasControl && hasAlt)
    {
        // The same as AltGr, which types characters such as @.
        return false;
    }
    if (hasAlt && (keys.key == VK_F4 || keys.key == VK_SPACE || keys.key == VK_TAB))
    {
        return false;
    }
    const bool isFunctionKey = keys.key >= VK_F1 && keys.key <= VK_F24;
    return hasControl || hasAlt || isFunctionKey;
}

} // namespace slipway
