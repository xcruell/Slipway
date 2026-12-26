#include "pch.h"
#include "Pages/Pages.h"

#include "Slipway/Controls/SettingsCard.h"
#include "Slipway/Controls/SplitPanes.h"
#include "Slipway/Controls/StyledElements.h"
#include "Slipway/Controls/SwitchButton.h"
#include "Slipway/Themes/ThemeResource.h"

namespace example
{

using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;

void ShowSplitView(Panel const& page, Services& services)
{
    const auto card = slipway::AddCard(page, services.sections, L"Split view", L"example.split");
    slipway::AddHint(card, L"Drag the border between both sides. The program remembers its position.");
    Grid grid;
    constexpr double Height = 260;
    grid.Height(Height);
    const auto add = [&](const wchar_t* name, int32_t column) {
        Border pane;
        pane.Background(slipway::ThemeResource<Media::Brush>(L"Selection"));
        pane.CornerRadius(slipway::ThemeResource<CornerRadius>(L"ControlRadius"));
        const auto text = slipway::CreateText(name, L"FormTextStyle");
        text.VerticalAlignment(VerticalAlignment::Center);
        pane.Child(text);
        Grid::SetColumn(pane, column);
        grid.Children().Append(pane);
        return pane;
    };
    add(L"Left", slipway::SplitPanes::Left);
    const auto right = add(L"Right", slipway::SplitPanes::Right);
    const auto panes =
        std::make_shared<slipway::SplitPanes>(std::vector{grid}, services.settings, services.errors);
    const auto split = [panes, right](bool isSplit) {
        panes->IsSplit(isSplit);
        right.Visibility(isSplit ? Visibility::Visible : Visibility::Collapsed);
    };
    split(true);
    card.Children().Append(slipway::CreateSwitchButton(L"Two sides", true, services.errors, split));
    card.Children().Append(grid);
}

} // namespace example
