#pragma once

#include "Slipway/Composition/ErrorReporter.h"
#include "Slipway/Themes/IconProvider.h"

namespace slipway
{

using FillPanel = std::function<void(winrt::Microsoft::UI::Xaml::Controls::Flyout const& panel)>;

// Opens above a bar of buttons. Its content is new each time, so that it always shows what is true.
[[nodiscard]] winrt::Microsoft::UI::Xaml::Controls::Flyout CreatePanelFlyout(FillPanel fill,
                                                                             const wchar_t* errorContext,
                                                                             ErrorReporter& errors);

// A small button with an icon that opens it. style is the name of a style in the themes of the program.
[[nodiscard]] winrt::Microsoft::UI::Xaml::Controls::Button CreatePanelButton(
    const wchar_t* name, IconProvider::ImageSource const& icon, const wchar_t* style,
    winrt::Microsoft::UI::Xaml::Controls::Flyout const& panel);

} // namespace slipway
