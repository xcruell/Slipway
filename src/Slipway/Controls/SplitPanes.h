#pragma once

#include "Slipway/Composition/ErrorReporter.h"
#include "Slipway/Composition/UserSettings.h"

namespace slipway
{

// Divides several grids that lie on top of each other into the same two columns, and lets the user move the
// border between them. Remembers its position in the settings.
class SplitPanes
{
public:
    // The columns of the panes in the grids. The border lies in between.
    static constexpr int32_t Left = 0;
    static constexpr int32_t Right = 2;

    // The border is created in the last grid.
    SplitPanes(std::vector<winrt::Microsoft::UI::Xaml::Controls::Grid> grids, UserSettings& settings,
               ErrorReporter& errors);

    // Without a split, the left pane takes all the space.
    void IsSplit(bool isSplit);

private:
    void CreateBorder(ErrorReporter& errors);
    static void Apply(const std::vector<winrt::Microsoft::UI::Xaml::Controls::Grid>& grids, double share,
                      bool isSplit);
    [[nodiscard]] double Share() const;

    std::vector<winrt::Microsoft::UI::Xaml::Controls::Grid> m_grids;
    UserSettings& m_settings;
    winrt::Microsoft::UI::Xaml::Controls::Primitives::Thumb m_border{nullptr};
};

} // namespace slipway
