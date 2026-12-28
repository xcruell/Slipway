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

namespace
{

// The colors for dark, light or contrast mode. Null if resources does not contain them.
ResourceDictionary FindColors(ResourceDictionary const& resources,
                              winrt::Windows::Foundation::IInspectable const& mode)
{
    const auto colors = resources.ThemeDictionaries().TryLookup(mode).try_as<ResourceDictionary>();
    if (colors && colors.HasKey(winrt::box_value(L"SurfaceHover")))
    {
        return colors;
    }
    for (const ResourceDictionary& merged : resources.MergedDictionaries())
    {
        if (const ResourceDictionary found = FindColors(merged, mode))
        {
            return found;
        }
    }
    return nullptr;
}

// Below the mouse and with the focus, the field looks as its style says. The template asks for these colors
// by name. They are given for every mode, because a window can be light while Windows is dark.
void KeepColors(TextBox const& field)
{
    for (const wchar_t* const name : {L"Default", L"Light", L"HighContrast"})
    {
        const auto mode = winrt::box_value(name);
        const ResourceDictionary colors = FindColors(Application::Current().Resources(), mode);
        const auto surface = colors.Lookup(winrt::box_value(L"SurfaceHover"));
        const auto border = colors.Lookup(winrt::box_value(L"TextSecondary"));
        const ResourceDictionary own;
        own.Insert(winrt::box_value(L"TextControlBackgroundPointerOver"), surface);
        own.Insert(winrt::box_value(L"TextControlBackgroundFocused"), surface);
        own.Insert(winrt::box_value(L"TextControlBorderBrushPointerOver"), border);
        field.Resources().ThemeDictionaries().Insert(mode, own);
    }
}

} // namespace

TextBox AddField(Panel const& panel, const wchar_t* name, const std::wstring& text)
{
    TextBox field;
    field.Style(ThemeResource<Style>(L"CardFieldStyle"));
    KeepColors(field);
    field.Text(text);
    field.SelectAll();
    Automation::AutomationProperties::SetName(field, name);
    panel.Children().Append(CreateText(name, L"FormHeadingStyle"));
    panel.Children().Append(field);
    return field;
}

} // namespace slipway
