#include "pch.h"
#include "Pages/Pages.h"

#include "Slipway/Controls/DraggableRows.h"
#include "Slipway/Controls/SettingsCard.h"
#include "Slipway/Controls/StyledElements.h"
#include "Slipway/Controls/TileReordering.h"
#include "Slipway/Themes/ThemeResource.h"

namespace example
{

using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;

void ShowLists(Panel const& page, Services& services)
{
    const auto rowsCard = slipway::AddCard(page, services.sections, L"Rows", L"example.rows");
    const auto order = slipway::AddHint(rowsCard, L"Drag the rows, or press Ctrl+Shift+arrow keys.");
    const std::vector<std::wstring> names{L"First", L"Second", L"Third", L"Fourth"};
    std::vector<StackPanel> rows;
    for (const std::wstring& name : names)
    {
        ContentControl content;
        content.Content(slipway::CreateText(name, L"SettingNameStyle"));
        content.VerticalAlignment(VerticalAlignment::Center);
        content.IsTabStop(true);
        rows.push_back(slipway::CreateDraggableRow(content));
    }
    slipway::AddDraggableRows(rowsCard, rows, services.errors,
                              [order, names](const std::vector<size_t>& places, size_t) {
                                  std::wstring text = L"Order:";
                                  for (const size_t place : places)
                                  {
                                      text += L" " + names[place];
                                  }
                                  order.Text(text);
                              });

    const auto tilesCard = slipway::AddCard(page, services.sections, L"Tiles", L"example.tiles");
    slipway::AddHint(tilesCard, L"The same for elements side by side.");
    const auto tiles = winrt::single_threaded_observable_vector<winrt::Windows::Foundation::IInspectable>();
    for (const slipway::IconName icon :
         {Icon::Folder, Icon::Pictures, Icon::File, Icon::Settings, Icon::Look})
    {
        Button tile;
        tile.Style(slipway::ThemeResource<Style>(L"ToolbarButtonStyle"));
        tile.Content(slipway::CreateIcon(services.icons.Get(icon), L"RowIconSize"));
        Automation::AutomationProperties::SetName(tile, icon.path);
        tiles.Append(tile);
    }
    ItemsRepeater repeater;
    StackLayout layout;
    layout.Orientation(Orientation::Horizontal);
    repeater.Layout(layout);
    repeater.ItemsSource(tiles);
    slipway::EnableTileReordering(
        repeater, services.errors,
        [tiles](int32_t from, int32_t to) {
            const auto tile = tiles.GetAt(from);
            tiles.RemoveAt(from);
            tiles.InsertAt(to, tile);
        },
        [] {});
    tilesCard.Children().Append(repeater);
}

} // namespace example
