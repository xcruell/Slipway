#pragma once

#include "Slipway/Composition/ErrorReporter.h"

namespace slipway
{

// A radio button that looks like a tile. Buttons in the same panel exclude each other. choose runs when the
// button becomes the chosen one.
[[nodiscard]] winrt::Microsoft::UI::Xaml::Controls::RadioButton CreateChoiceButton(
    winrt::hstring const& name, winrt::Windows::Foundation::IInspectable const& content, bool isChosen,
    ErrorReporter& errors, std::function<void()> choose);

} // namespace slipway
