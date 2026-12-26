#pragma once

#include "Slipway/Commands/CustomShortcuts.h"
#include "Slipway/Settings/CommonCards.h"
#include "Slipway/Themes/IconProvider.h"

namespace slipway
{

// Belongs to a view and cannot be changed.
struct FixedShortcut
{
    std::wstring name;
    // As shown to the user.
    std::wstring text;
    // Those that no command can have therefore. Empty if they are not in question anyway.
    std::vector<KeyCombination> keys;
};

// Lets the user change the shortcut of every command that has an id. read returns the commands as they are
// at the moment. It has to stay valid as long as the card.
void AddShortcutsCard(TopicsPage& page, CollapsibleSections& sections,
                      std::function<std::vector<Command>()> read, std::vector<FixedShortcut> fixed,
                      CustomShortcuts& shortcuts, IconProvider& icons, ErrorReporter& errors);

} // namespace slipway
