#include "pch.h"
#include "Slipway/Controls/SettingsCard.h"

#include "Slipway/Controls/ChoiceButton.h"
#include "Slipway/Controls/StyledElements.h"
#include "Slipway/Themes/ThemeResource.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;

StackPanel AddCard(Panel const& page, CollapsibleSections& sections, const wchar_t* name, const wchar_t* id,
                   SectionStart start)
{
    Primitives::ToggleButton heading;
    heading.Style(ThemeResource<Style>(L"SettingsSectionStyle"));
    StackPanel content;
    content.Margin(ThemeResource<Thickness>(L"SettingsContentMargin"));
    sections.Connect(heading, name, id, content, start);
    StackPanel lines;
    lines.Children().Append(heading);
    lines.Children().Append(content);
    Border card;
    card.Style(ThemeResource<Style>(L"SettingsCardStyle"));
    card.Child(lines);
    page.Children().Append(card);
    return content;
}

TextBlock AddHint(Panel const& card, std::wstring_view text)
{
    const auto hint = CreateText(text, L"SettingsTextStyle");
    card.Children().Append(hint);
    return hint;
}

void AddChoices(Panel const& card, const wchar_t* name, std::vector<SettingChoice> choices,
                ErrorReporter& errors)
{
    const auto label = CreateText(name, L"SettingNameStyle");
    label.Margin(ThemeResource<Thickness>(L"SettingRowMargin"));
    card.Children().Append(label);
    VariableSizedWrapGrid row;
    row.Orientation(Orientation::Horizontal);
    row.ItemHeight(ThemeResource<double>(L"ChoiceHeight"));
    row.MaximumRowsOrColumns(4);
    for (SettingChoice& choice : choices)
    {
        const winrt::hstring text{choice.name};
        const auto button = CreateChoiceButton(text, winrt::box_value(text), choice.isChosen, errors,
                                               std::move(choice.choose));
        button.Width(ThemeResource<double>(L"WideChoiceWidth"));
        row.Children().Append(button);
    }
    card.Children().Append(row);
}

Button AddButton(Panel const& card, const wchar_t* name, ErrorReporter& errors, std::function<void()> click)
{
    Button button;
    button.Style(ThemeResource<Style>(L"DialogButtonStyle"));
    button.Margin(ThemeResource<Thickness>(L"SettingRowMargin"));
    button.HorizontalAlignment(HorizontalAlignment::Left);
    button.Content(winrt::box_value(winrt::hstring{name}));
    button.Click([click = std::move(click), &errors](auto&&, auto&&) { errors.Guard(L"Settings", click); });
    card.Children().Append(button);
    return button;
}

} // namespace slipway
