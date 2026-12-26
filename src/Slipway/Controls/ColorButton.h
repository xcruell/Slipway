#pragma once

#include "Slipway/Composition/ErrorReporter.h"

namespace slipway
{

// A button that opens the choice of a color, and shows the current one in a circle.
class ColorButton
{
public:
    // Colors are 0xRRGGBB. pick runs for every color that the user touches, but not for Show.
    ColorButton(const wchar_t* name, ErrorReporter& errors, std::function<void(uint32_t color)> pick);

    [[nodiscard]] winrt::Microsoft::UI::Xaml::Controls::Button Element() const;
    void Show(uint32_t color) const;

private:
    winrt::Microsoft::UI::Xaml::Controls::Button m_button;
    winrt::Microsoft::UI::Xaml::Controls::ColorPicker m_picker;
    winrt::Microsoft::UI::Xaml::Media::SolidColorBrush m_fill;
    // Shared with the event handler.
    std::shared_ptr<bool> m_isShowing{std::make_shared<bool>(false)};
};

[[nodiscard]] winrt::Windows::UI::Color ToColor(uint32_t rgb);

} // namespace slipway
