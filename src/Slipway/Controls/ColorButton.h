#pragma once

#include "Slipway/Composition/ErrorReporter.h"

namespace slipway
{

// The choice of a color, for any element that can open a flyout.
class ColorFlyout
{
public:
    // Colors are 0xRRGGBB. pick runs for every color that the user touches, but not for Show.
    ColorFlyout(ErrorReporter& errors, std::function<void(uint32_t color)> pick);

    [[nodiscard]] winrt::Microsoft::UI::Xaml::Controls::Flyout Element() const;
    void Show(uint32_t color) const;

private:
    winrt::Microsoft::UI::Xaml::Controls::Flyout m_flyout;
    winrt::Microsoft::UI::Xaml::Controls::ColorPicker m_picker;
    // Shared with the event handler.
    std::shared_ptr<bool> m_isShowing{std::make_shared<bool>(false)};
};

// A button that opens the choice of a color, and shows the current one in a circle.
class ColorButton
{
public:
    // As for ColorFlyout.
    ColorButton(const wchar_t* name, ErrorReporter& errors, std::function<void(uint32_t color)> pick);

    [[nodiscard]] winrt::Microsoft::UI::Xaml::Controls::Button Element() const;
    void Show(uint32_t color) const;

private:
    winrt::Microsoft::UI::Xaml::Controls::Button m_button;
    ColorFlyout m_flyout;
    winrt::Microsoft::UI::Xaml::Media::SolidColorBrush m_fill;
};

[[nodiscard]] winrt::Windows::UI::Color ToColor(uint32_t rgb);

} // namespace slipway
