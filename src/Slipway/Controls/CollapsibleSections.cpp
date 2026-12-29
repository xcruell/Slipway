#include "pch.h"
#include "Slipway/Controls/CollapsibleSections.h"

#include "Slipway/Controls/Motion.h"
#include "Slipway/Themes/ThemeResource.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;
using Controls::Primitives::ToggleButton;

namespace
{

void Show(UIElement const& content, bool isVisible)
{
    content.Visibility(isVisible ? Visibility::Visible : Visibility::Collapsed);
}

} // namespace

CollapsibleSections::CollapsibleSections(UserSettings& settings, ErrorReporter& errors)
    : m_settings{settings}, m_errors{errors}
{
}

void CollapsibleSections::Connect(ToggleButton const& heading, const wchar_t* name, const wchar_t* id,
                                  UIElement const& content, SectionStart start)
{
    const bool isOpen = IsOpen(id, start);
    heading.Content(winrt::box_value(winrt::hstring{name}));
    heading.IsChecked(isOpen);
    Show(content, isOpen);
    heading.Click([this, id = std::wstring{id}, start, weakContent = winrt::make_weak(content)](
                      winrt::Windows::Foundation::IInspectable const& sender, auto&&) {
        m_errors.Guard(L"Section", [&] {
            const bool isChecked = sender.as<ToggleButton>().IsChecked().Value();
            Remember(id, start, isChecked);
            if (const auto target = weakContent.get())
            {
                Show(target, isChecked);
                if (isChecked)
                {
                    // As if it came out of the heading.
                    FadeIn(target, {0, -static_cast<float>(ThemeResource<double>(L"GlideDistance")), 0});
                }
            }
        });
    });
}

bool CollapsibleSections::IsOpen(const std::wstring& id, SectionStart start) const
{
    const Settings& settings = m_settings.Current();
    return start == SectionStart::Open
               ? std::ranges::find(settings.collapsedSections, id) == settings.collapsedSections.end()
               : std::ranges::find(settings.expandedSections, id) != settings.expandedSections.end();
}

void CollapsibleSections::Remember(const std::wstring& id, SectionStart start, bool isOpen)
{
    m_settings.Change([&](Settings& settings) {
        // Only what differs from the start is listed.
        const bool startsOpen = start == SectionStart::Open;
        auto& changed = startsOpen ? settings.collapsedSections : settings.expandedSections;
        std::erase(changed, id);
        if (isOpen != startsOpen)
        {
            changed.push_back(id);
        }
    });
}

} // namespace slipway
