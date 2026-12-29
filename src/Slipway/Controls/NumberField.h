#pragma once

#include "Slipway.Core/Domain/WholeNumber.h"
#include "Slipway/Composition/ErrorReporter.h"

namespace slipway
{

// A field for a whole number, with its name above. While it has the focus, the mouse wheel and the arrow keys
// change the number. It accepts nothing but digits, but it can be empty: read it with ParseWholeNumber.
winrt::Microsoft::UI::Xaml::Controls::TextBox AddNumberField(
    winrt::Microsoft::UI::Xaml::Controls::Panel const& panel, const wchar_t* name, int number,
    NumberRange range, ErrorReporter& errors);

} // namespace slipway
