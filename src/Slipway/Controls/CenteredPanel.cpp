#include "pch.h"
#include "Controls/CenteredPanel.h"
#if __has_include("Slipway.CenteredPanel.g.cpp")
#include "Slipway.CenteredPanel.g.cpp"
#endif

namespace winrt::Slipway::implementation
{

Windows::Foundation::Size CenteredPanel::MeasureOverride(Windows::Foundation::Size const& availableSize)
{
    Windows::Foundation::Size largest{};
    for (const auto& child : Children())
    {
        child.Measure(availableSize);
        largest.Width = std::max(largest.Width, child.DesiredSize().Width);
        largest.Height = std::max(largest.Height, child.DesiredSize().Height);
    }
    return largest;
}

Windows::Foundation::Size CenteredPanel::ArrangeOverride(Windows::Foundation::Size const& finalSize)
{
    for (const auto& child : Children())
    {
        const auto size = child.DesiredSize();
        child.Arrange(
            {(finalSize.Width - size.Width) / 2, (finalSize.Height - size.Height) / 2, size.Width, size.Height});
    }
    return finalSize;
}

} // namespace winrt::Slipway::implementation
