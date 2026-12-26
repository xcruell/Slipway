#pragma once

#include "Slipway/Composition/UserSettings.h"
#include "Slipway/Controls/Dialog.h"
#include "Slipway/Themes/IconProvider.h"
#include "Slipway/Themes/ThemeService.h"

namespace slipway
{

struct WelcomeServices
{
    UserSettings& settings;
    ThemeService& themes;
    IconProvider& icons;
    DialogQueue& dialogs;
    ErrorReporter& errors;
};

// Call it before the window appears. Greets whoever starts the program for the very first time: language,
// color style, light or dark. Does nothing at any other time. changeLanguage opens a new window, which has to
// call this again.
void WelcomeAtFirstStart(winrt::Microsoft::UI::Xaml::FrameworkElement const& owner,
                         const wchar_t* programName, IconName logo, const WelcomeServices& services,
                         std::function<void()> changeLanguage);

} // namespace slipway
