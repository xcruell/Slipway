#pragma once

#include "Slipway/Composition/ErrorReporter.h"

namespace slipway
{

// Runs action when the middle mouse button is pressed on element. Users know it from the tabs of browsers.
void OnMiddleClick(
    winrt::Microsoft::UI::Xaml::UIElement const& element, ErrorReporter& errors,
    std::function<void(winrt::Microsoft::UI::Xaml::Input::PointerRoutedEventArgs const& args)> action);

} // namespace slipway
