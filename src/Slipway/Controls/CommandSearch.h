#pragma once

#include "Slipway/Commands/Command.h"
#include "Slipway/Controls/Dialog.h"
#include "Slipway/Themes/IconProvider.h"

namespace slipway
{

// Lets the user find a command by its name and run it. Offers those that are available at the moment, and
// each name once.
void ShowCommandSearch(winrt::Microsoft::UI::Xaml::FrameworkElement const& owner,
                       std::vector<Command> commands, DialogQueue& dialogs, IconProvider& icons,
                       ErrorReporter& errors);

} // namespace slipway
