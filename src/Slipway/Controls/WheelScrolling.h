#pragma once

#include "Slipway/Composition/ErrorReporter.h"
#include "Slipway/Composition/UserSettings.h"

namespace slipway
{

// How the mouse wheel scrolls. By default WinUI moves only about 38 units per notch, which feels sluggish.
// This follows the Windows settings, lets the user choose the speed, and turns several notches into one even
// movement. Remembers the speed in the settings. Use it only on the UI thread.
class WheelScrolling
{
public:
    static constexpr double MinimumSpeed = 0.5;
    static constexpr double MaximumSpeed = 3;

    WheelScrolling(UserSettings& settings, ErrorReporter& errors);
    WheelScrolling(const WheelScrolling&) = delete;
    WheelScrolling& operator=(const WheelScrolling&) = delete;

    // Replaces how view reacts to the mouse wheel. This object has to outlive it.
    void Enable(winrt::Microsoft::UI::Xaml::Controls::ScrollView const& view);

    // 1 is normal.
    [[nodiscard]] double Speed() const noexcept;
    // Speeds outside of the limits are adjusted to them.
    void Speed(double speed);
    void ResetSpeed();

private:
    [[nodiscard]] double DistancePerNotch(winrt::Microsoft::UI::Xaml::Controls::ScrollView const& view) const;

    UserSettings& m_settings;
    ErrorReporter& m_errors;
    winrt::Windows::UI::ViewManagement::UISettings m_animations;
};

} // namespace slipway
