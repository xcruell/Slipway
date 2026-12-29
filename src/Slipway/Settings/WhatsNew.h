#pragma once

#include "Slipway/Composition/UserSettings.h"
#include "Slipway/Controls/Dialog.h"
#include "Slipway/Controls/Notices.h"
#include "Slipway/Controls/WheelScrolling.h"

namespace slipway
{

struct WhatsNewServices
{
    UserSettings& settings;
    DialogQueue& dialogs;
    Notices& notices;
    WheelScrolling& scrolling;
    ErrorReporter& errors;
};

// The changes of all versions, the newest first. They come with the program, so nothing is downloaded. Does
// nothing if the program has none.
void ShowWhatsNew(winrt::Microsoft::UI::Xaml::FrameworkElement const& owner, DialogQueue& dialogs,
                  WheelScrolling& scrolling);

// Call it before the window appears. The first start after an update says so in a notice, which leads to the
// changes.
void TellAboutUpdate(winrt::Microsoft::UI::Xaml::FrameworkElement const& owner, const wchar_t* programName,
                     const wchar_t* version, const WhatsNewServices& services);

} // namespace slipway
