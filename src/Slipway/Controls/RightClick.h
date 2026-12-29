#pragma once

#include "Slipway/Composition/ErrorReporter.h"

namespace slipway
{

// Asks for a menu when the right mouse button is released, or when the user wants one with a key or a finger.
// WinUI itself is silent if the mouse moves by a few pixels during the click. source is what was clicked.
// position is relative to element, and empty if a key was used.
void OnMenuRequested(winrt::Microsoft::UI::Xaml::UIElement const& element, ErrorReporter& errors,
                     std::function<void(winrt::Windows::Foundation::IInspectable const& source,
                                        std::optional<winrt::Windows::Foundation::Point> position)>
                         show);

} // namespace slipway
