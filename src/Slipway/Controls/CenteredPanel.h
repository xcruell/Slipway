#pragma once

#include "Slipway.CenteredPanel.g.h"

namespace winrt::Slipway::implementation
{

struct CenteredPanel : CenteredPanelT<CenteredPanel>
{
    Windows::Foundation::Size MeasureOverride(Windows::Foundation::Size const& availableSize);
    Windows::Foundation::Size ArrangeOverride(Windows::Foundation::Size const& finalSize);
};

} // namespace winrt::Slipway::implementation

namespace winrt::Slipway::factory_implementation
{

struct CenteredPanel : CenteredPanelT<CenteredPanel, implementation::CenteredPanel>
{
};

} // namespace winrt::Slipway::factory_implementation
