#pragma once

namespace slipway
{

// style is the name of a style in Themes.
[[nodiscard]] winrt::Microsoft::UI::Xaml::Controls::TextBlock CreateText(std::wstring_view text,
                                                                         const wchar_t* style);
// A square image. size is the name of a size in Themes.
[[nodiscard]] winrt::Microsoft::UI::Xaml::Controls::Image CreateIcon(
    winrt::Microsoft::UI::Xaml::Media::ImageSource const& source, const wchar_t* size);

// A field for text in a dialog, with its name above.
winrt::Microsoft::UI::Xaml::Controls::TextBox AddField(
    winrt::Microsoft::UI::Xaml::Controls::Panel const& panel, const wchar_t* name, const std::wstring& text);

} // namespace slipway
