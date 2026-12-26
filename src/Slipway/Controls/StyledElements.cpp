#include "pch.h"
#include "Slipway/Controls/StyledElements.h"

#include "Slipway/Themes/ThemeResource.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;

TextBlock CreateText(std::wstring_view text, const wchar_t* style)
{
    TextBlock block;
    block.Style(ThemeResource<Style>(style));
    block.Text(text);
    return block;
}

Image CreateIcon(Media::ImageSource const& source, const wchar_t* size)
{
    Image image;
    image.Source(source);
    image.Width(ThemeResource<double>(size));
    image.Height(ThemeResource<double>(size));
    return image;
}

TextBox AddField(Panel const& panel, const wchar_t* name, const std::wstring& text)
{
    TextBox field;
    field.Style(ThemeResource<Style>(L"DialogFieldStyle"));
    // The usual colors can hardly be seen on a card.
    const auto surface = ThemeResource<Media::Brush>(L"SurfaceHover");
    const auto border = ThemeResource<Media::Brush>(L"TextSecondary");
    field.Background(surface);
    field.BorderBrush(border);
    field.Resources().Insert(winrt::box_value(L"TextControlBackgroundPointerOver"), surface);
    field.Resources().Insert(winrt::box_value(L"TextControlBackgroundFocused"), surface);
    field.Resources().Insert(winrt::box_value(L"TextControlBorderBrushPointerOver"), border);
    field.Text(text);
    field.SelectAll();
    Automation::AutomationProperties::SetName(field, name);
    panel.Children().Append(CreateText(name, L"FormHeadingStyle"));
    panel.Children().Append(field);
    return field;
}

} // namespace slipway
