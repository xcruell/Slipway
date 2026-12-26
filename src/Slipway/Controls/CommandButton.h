#pragma once

#include "Slipway/Composition/ErrorReporter.h"
#include "Slipway/Themes/IconProvider.h"
#include "Slipway/Commands/Command.h"

namespace slipway
{

// Turns button into an icon button that runs the command. The result shows whether the command is available.
// Call it whenever that may have changed.
[[nodiscard]] std::function<void()> ConnectCommandButton(
    winrt::Microsoft::UI::Xaml::Controls::Button const& button, Command command, IconProvider& icons,
    ErrorReporter& errors);

} // namespace slipway
