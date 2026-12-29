#include "pch.h"
#include "Slipway/Controls/SplitPanes.h"

#include "Slipway.Core/Language/Language.h"
#include "Slipway/Controls/DraggableBorder.h"
#include "Slipway/Themes/ThemeResource.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;

namespace
{

constexpr double Half = 0.5;
// Neither pane becomes narrower than this part of the space.
constexpr double SmallestShare = 0.2;

} // namespace

SplitPanes::SplitPanes(std::vector<Grid> grids, UserSettings& settings, ErrorReporter& errors)
    : m_grids{std::move(grids)}, m_settings{settings}
{
    for (const Grid& grid : m_grids)
    {
        for (int column = Left; column <= Right; ++column)
        {
            grid.ColumnDefinitions().Append(ColumnDefinition{});
        }
    }
    CreateBorder(errors);
    IsSplit(false);
}

void SplitPanes::CreateBorder(ErrorReporter& errors)
{
    const Grid host = m_grids.back();
    // Weak, because the grid owns the border.
    std::vector<winrt::weak_ref<Grid>> weakGrids;
    std::ranges::transform(m_grids, std::back_inserter(weakGrids),
                           [](const Grid& grid) { return winrt::make_weak(grid); });
    const auto moveTo = [weakGrids, &settings = m_settings](double share) {
        std::vector<Grid> grids;
        for (const auto& weakGrid : weakGrids)
        {
            if (const auto grid = weakGrid.get())
            {
                grids.push_back(grid);
            }
        }
        const double limited = std::clamp(share, SmallestShare, 1 - SmallestShare);
        settings.Change([limited](Settings& values) { values.splitShare = limited; });
        Apply(grids, limited, true);
    };
    m_border = CreateDraggableBorder(
        CurrentTexts().splitView(), errors,
        [moveTo, weakHost = winrt::make_weak(host)](double distance) {
            const auto grid = weakHost.get();
            if (grid && grid.ActualWidth() > 0)
            {
                const double left = grid.ColumnDefinitions().GetAt(Left).ActualWidth();
                const double right = grid.ColumnDefinitions().GetAt(Right).ActualWidth();
                if (left + right > 0)
                {
                    moveTo((left + distance) / (left + right));
                }
            }
        },
        [moveTo] { moveTo(Half); });
    Grid::SetColumn(m_border, Left + 1);
    host.Children().Append(m_border);
}

void SplitPanes::IsSplit(bool isSplit)
{
    m_border.Visibility(isSplit ? Visibility::Visible : Visibility::Collapsed);
    Apply(m_grids, Share(), isSplit);
}

double SplitPanes::Share() const
{
    return std::clamp(m_settings.Current().splitShare.value_or(Half), SmallestShare, 1 - SmallestShare);
}

void SplitPanes::Apply(const std::vector<Grid>& grids, double share, bool isSplit)
{
    const auto star = [](double value) {
        return GridLengthHelper::FromValueAndType(value, GridUnitType::Star);
    };
    for (const Grid& grid : grids)
    {
        const auto columns = grid.ColumnDefinitions();
        columns.GetAt(Left).Width(star(isSplit ? share : 1));
        columns.GetAt(Left + 1).Width(
            GridLengthHelper::FromPixels(isSplit ? ThemeResource<double>(L"PaneSpacing") : 0));
        columns.GetAt(Right).Width(isSplit ? star(1 - share) : GridLengthHelper::FromPixels(0));
    }
}

} // namespace slipway
