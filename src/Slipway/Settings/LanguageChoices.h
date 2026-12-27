#pragma once

#include "Slipway/Composition/ErrorReporter.h"
#include "Slipway/Composition/UserSettings.h"
#include "Slipway/Themes/IconProvider.h"

namespace slipway
{

// Adds the languages to choose from, each with its flag. changed runs after the choice is stored.
void AddLanguageChoices(winrt::Microsoft::UI::Xaml::Controls::Panel const& panel, UserSettings& settings,
                        IconProvider& icons, ErrorReporter& errors, std::function<void()> changed);

} // namespace slipway
