#pragma once

#include "Slipway/Themes/ThemeService.h"

namespace slipway
{

// Tiles for all color styles, also for the one with colors of the user. changed runs after each choice.
void AddStyleChoices(winrt::Microsoft::UI::Xaml::Controls::Panel const& panel, ThemeService& themes,
                     ErrorReporter& errors, std::function<void()> changed);
// Light, dark, or like Windows.
void AddModeChoices(winrt::Microsoft::UI::Xaml::Controls::Panel const& panel, ThemeService& themes,
                    ErrorReporter& errors, std::function<void()> changed);

} // namespace slipway
