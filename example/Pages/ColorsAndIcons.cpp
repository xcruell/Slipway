#include "pch.h"
#include "Pages/Pages.h"

#include "Slipway/Controls/ColorButton.h"
#include "Slipway/Controls/SettingsCard.h"
#include "Slipway/Controls/StyledElements.h"
#include "Slipway/Themes/ThemeResource.h"

namespace example
{

using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;

void ShowColorsAndIcons(Panel const& page, Services& services)
{
    const auto colors = slipway::AddCard(page, services.sections, L"Choice of a color", L"example.colors");
    const auto code = slipway::AddHint(colors, L"The color styles of the program are in its settings.");
    constexpr uint32_t Start = 0x3A9BF5;
    const slipway::ColorButton button{L"Color", services.errors,
                                      [code](uint32_t color) { code.Text(std::format(L"#{:06X}", color)); }};
    button.Show(Start);
    colors.Children().Append(button.Element());

    const auto icons = slipway::AddCard(page, services.sections, L"Icons", L"example.icons");
    slipway::AddHint(icons, L"The ones that every program gets.");
    ItemsRepeater repeater;
    UniformGridLayout layout;
    const double spacing = slipway::ThemeResource<double>(L"SettingsCardSpacing");
    layout.MinColumnSpacing(spacing);
    layout.MinRowSpacing(spacing);
    repeater.Layout(layout);
    const auto images = winrt::single_threaded_vector<winrt::Windows::Foundation::IInspectable>();
    for (const slipway::IconName icon :
         {Icon::Refresh, Icon::Cut,     Icon::Copy,     Icon::Paste,    Icon::Delete, Icon::Undo,
          Icon::Add,     Icon::Discard, Icon::Open,     Icon::Link,     Icon::More,   Icon::Properties,
          Icon::Folder,  Icon::File,    Icon::Pictures, Icon::Settings, Icon::Recent, Icon::Warning,
          Icon::Look,    Icon::Edit,    Icon::Save,     Icon::Files,    Icon::Mouse,  Icon::Keyboard,
          Icon::Update,  Icon::Language})
    {
        const auto image = slipway::CreateIcon(services.icons.Get(icon), L"SwatchSize");
        ToolTipService::SetToolTip(image, winrt::box_value(icon.path));
        images.Append(image);
    }
    repeater.ItemsSource(images);
    icons.Children().Append(repeater);
}

} // namespace example
