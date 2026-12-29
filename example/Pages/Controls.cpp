#include "pch.h"
#include "Pages/Pages.h"

#include "Slipway/Controls/InstantToolTip.h"
#include "Slipway/Controls/NumberField.h"
#include "Slipway/Controls/SettingsCard.h"
#include "Slipway/Controls/SwitchButton.h"
#include "Slipway/Controls/ValueSlider.h"

namespace example
{

using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;

void ShowControls(Panel const& page, Services& services)
{
    auto& errors = services.errors;
    const auto buttons = slipway::AddCard(page, services.sections, L"Buttons", L"example.buttons");
    const auto count = slipway::AddHint(buttons, L"Not clicked yet.");
    slipway::AddButton(buttons, L"Click me", errors, [count, clicks = std::make_shared<int>()] {
        count.Text(std::format(L"Clicked {} times.", ++*clicks));
    });
    const auto disabled = slipway::AddButton(buttons, L"Not available", errors, [] {});
    disabled.IsEnabled(false);
    const auto instant = slipway::AddButton(buttons, L"Tooltip without delay", errors, [] {});
    ToolTip toolTip;
    toolTip.Content(winrt::box_value(L"Appears as soon as the mouse is here."));
    ToolTipService::SetToolTip(instant, toolTip);
    slipway::ShowInstantly(toolTip, instant, errors);

    const auto choices = slipway::AddCard(page, services.sections, L"Choices", L"example.choices");
    const auto chosen = slipway::AddHint(choices, L"Nothing chosen since the start.");
    std::vector<slipway::SettingChoice> options;
    for (const wchar_t* const name : {L"Small", L"Medium", L"Large"})
    {
        options.push_back({name, name == std::wstring_view{L"Medium"},
                           [chosen, name] { chosen.Text(std::format(L"Chosen: {}", name)); }});
    }
    slipway::AddChoices(choices, L"One of several options", std::move(options), errors);
    choices.Children().Append(slipway::CreateSwitchButton(L"A switch", true, errors, [chosen](bool isOn) {
        chosen.Text(isOn ? L"The switch is on." : L"The switch is off.");
    }));

    const auto numbers = slipway::AddCard(page, services.sections, L"Numbers", L"example.numbers");
    slipway::AddNumberField(numbers, L"Click here and turn the mouse wheel", 1, {0, 999}, errors);

    const auto sliders = slipway::AddCard(page, services.sections, L"Sliders", L"example.sliders");
    constexpr double Start = 50;
    const auto value = std::make_shared<double>(Start);
    const slipway::ValueSlider slider{{.name = L"Double click to reset",
                                       .unit = L"%",
                                       .factor = 1,
                                       .minimum = 0,
                                       .maximum = 100,
                                       .step = 1,
                                       .read = [value] { return *value; },
                                       .write = [value](double changed) { *value = changed; },
                                       .reset = [value] { *value = Start; }},
                                      errors};
    sliders.Children().Append(slider.Element());

    const auto closed = slipway::AddCard(page, services.sections, L"Closed at first", L"example.closed",
                                         slipway::SectionStart::Closed);
    slipway::AddHint(closed, L"Every card can be closed with its heading. The program remembers which are.");
}

} // namespace example
