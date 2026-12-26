#pragma once

#include "Slipway/Controls/CollapsibleSections.h"

namespace slipway
{

// One of several options, of which only one can be active.
struct SettingChoice
{
    const wchar_t* name;
    bool isChosen;
    std::function<void()> choose;
};

// Adds a card with a heading to a page of the settings, and returns the panel for its content. id is the name
// of the section in the settings.
winrt::Microsoft::UI::Xaml::Controls::StackPanel AddCard(
    winrt::Microsoft::UI::Xaml::Controls::Panel const& page, CollapsibleSections& sections,
    const wchar_t* name, const wchar_t* id, SectionStart start = SectionStart::Open);

// Explains the settings above or below.
winrt::Microsoft::UI::Xaml::Controls::TextBlock AddHint(
    winrt::Microsoft::UI::Xaml::Controls::Panel const& card, std::wstring_view text);

// The name of the setting, and its options below.
void AddChoices(winrt::Microsoft::UI::Xaml::Controls::Panel const& card, const wchar_t* name,
                std::vector<SettingChoice> choices, ErrorReporter& errors);

winrt::Microsoft::UI::Xaml::Controls::Button AddButton(
    winrt::Microsoft::UI::Xaml::Controls::Panel const& card, const wchar_t* name, ErrorReporter& errors,
    std::function<void()> click);

} // namespace slipway
