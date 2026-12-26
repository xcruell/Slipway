#include "pch.h"
#include "Slipway/Controls/ValueSlider.h"

#include "Slipway/Controls/StyledElements.h"
#include "Slipway.Core/Language/Language.h"
#include "Slipway/Themes/ThemeResource.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;
using winrt::Windows::Foundation::IInspectable;

namespace
{

constexpr const wchar_t* ErrorContext = L"Slider";

} // namespace

ValueSlider::ValueSlider(Description description, ErrorReporter& errors)
    : m_state{std::make_shared<State>(std::move(description), CreateText({}, L"SettingValueStyle"))}
{
    const Description& values = m_state->description;
    const auto name = CreateText(values.name, L"SettingNameStyle");
    m_state->text.HorizontalAlignment(HorizontalAlignment::Right);
    Grid header;
    header.Children().Append(name);
    header.Children().Append(m_state->text);

    Automation::AutomationProperties::SetName(m_slider, values.name);
    ToolTipService::SetToolTip(m_slider,
                               winrt::box_value(winrt::hstring{CurrentTexts().doubleClickResets()}));
    m_slider.IsThumbToolTipEnabled(false);
    m_slider.StepFrequency(values.step);
    m_slider.Maximum(values.maximum * values.factor);
    m_slider.Minimum(values.minimum * values.factor);
    m_panel.Margin(ThemeResource<Thickness>(L"SettingRowMargin"));
    m_panel.Children().Append(header);
    m_panel.Children().Append(m_slider);
    Update();
    m_slider.ValueChanged([state = m_state, &errors](IInspectable const& sender, auto const& args) {
        errors.Guard(ErrorContext, [&] {
            state->description.write(args.NewValue() / state->description.factor);
            Show(*state, sender.as<Slider>());
        });
    });
    ResetOnDoubleClick(errors);
}

void ValueSlider::ResetOnDoubleClick(ErrorReporter& errors) const
{
    const auto reset = [](const State& state, Slider const& slider) {
        state.description.reset();
        Show(state, slider);
    };
    m_slider.DoubleTapped([state = m_state, reset, &errors](IInspectable const& sender, auto&&) {
        errors.Guard(ErrorContext, [&] {
            state->isResetting = true;
            reset(*state, sender.as<Slider>());
        });
    });
    const auto onPointer = [&errors, state = m_state](auto action) {
        return winrt::box_value(
            Input::PointerEventHandler{[&errors, state, action](IInspectable const& sender, auto&&) {
                errors.Guard(ErrorContext, [&] { action(*state, sender.as<Slider>()); });
            }});
    };
    // The slider marks these events as handled.
    constexpr bool HandledToo = true;
    m_slider.AddHandler(UIElement::PointerPressedEvent(),
                        onPointer([](State& state, auto&&) { state.isResetting = false; }), HandledToo);
    // The button may still be down after a double click, and then the smallest movement drags the thumb back.
    m_slider.AddHandler(UIElement::PointerReleasedEvent(),
                        onPointer([reset](State& state, Slider const& slider) {
                            if (std::exchange(state.isResetting, false))
                            {
                                reset(state, slider);
                            }
                        }),
                        HandledToo);
}

FrameworkElement ValueSlider::Element() const
{
    return m_panel;
}

void ValueSlider::Show(const State& state, Slider const& slider)
{
    const double shown = state.description.read() * state.description.factor;
    state.text.Text(std::format(L"{} {}", std::lround(shown), state.description.unit));
    slider.Value(shown);
}

void ValueSlider::Update() const
{
    Show(*m_state, m_slider);
}

void ValueSlider::Reset() const
{
    m_state->description.reset();
    Update();
}

void ValueSlider::IsEnabled(bool isEnabled) const
{
    m_slider.IsEnabled(isEnabled);
    m_panel.Opacity(isEnabled ? 1.0 : ThemeResource<double>(L"DisabledOpacity"));
}

} // namespace slipway
