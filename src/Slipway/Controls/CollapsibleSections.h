#pragma once

#include "Slipway/Composition/ErrorReporter.h"
#include "Slipway/Composition/UserSettings.h"

namespace slipway
{

enum class SectionStart
{
    Open,
    // For options that few people need.
    Closed,
};

// Headings that hide or show what is below them, in the sidebar and the settings. Remembers which are open.
class CollapsibleSections
{
public:
    CollapsibleSections(UserSettings& settings, ErrorReporter& errors);
    CollapsibleSections(const CollapsibleSections&) = delete;
    CollapsibleSections& operator=(const CollapsibleSections&) = delete;

    // id is the name of the section in the settings. start applies until the user has decided.
    void Connect(winrt::Microsoft::UI::Xaml::Controls::Primitives::ToggleButton const& heading,
                 const wchar_t* name, const wchar_t* id, winrt::Microsoft::UI::Xaml::UIElement const& content,
                 SectionStart start = SectionStart::Open);

private:
    [[nodiscard]] bool IsOpen(const std::wstring& id, SectionStart start) const;
    void Remember(const std::wstring& id, SectionStart start, bool isOpen);

    UserSettings& m_settings;
    ErrorReporter& m_errors;
};

} // namespace slipway
