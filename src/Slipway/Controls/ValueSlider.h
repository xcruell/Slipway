#pragma once

#include "Slipway/Composition/ErrorReporter.h"

namespace slipway
{

// A slider with its name and value above. A double click resets it.
class ValueSlider
{
public:
    struct Description
    {
        std::wstring name;
        const wchar_t* unit;
        // From the value to the number that the user sees.
        double factor;
        double minimum;
        double maximum;
        // As the user sees it.
        double step;
        std::function<double()> read;
        std::function<void(double value)> write;
        std::function<void()> reset;
    };

    ValueSlider(Description description, ErrorReporter& errors);

    [[nodiscard]] winrt::Microsoft::UI::Xaml::FrameworkElement Element() const;
    // Call it when the value may have changed elsewhere.
    void Update() const;
    void Reset() const;
    void IsEnabled(bool isEnabled) const;

private:
    // Shared with the event handlers.
    struct State
    {
        Description description;
        winrt::Microsoft::UI::Xaml::Controls::TextBlock text;
        bool isResetting{};
    };
    static void Show(const State& state, winrt::Microsoft::UI::Xaml::Controls::Slider const& slider);

    void ResetOnDoubleClick(ErrorReporter& errors) const;

    std::shared_ptr<State> m_state;
    winrt::Microsoft::UI::Xaml::Controls::Slider m_slider;
    winrt::Microsoft::UI::Xaml::Controls::StackPanel m_panel;
};

} // namespace slipway
