#pragma once

#include "Slipway/Composition/ErrorReporter.h"
#include "Slipway/Themes/IconProvider.h"

namespace slipway
{

enum class TabState
{
    Inactive,
    // Visible as well, for example on the other side of a split view.
    Visible,
    Active,
};

struct TabHeader
{
    std::wstring name;
    // Usually the complete path.
    std::wstring toolTip;
    winrt::Microsoft::UI::Xaml::Media::ImageSource icon{nullptr};
    TabState state{TabState::Inactive};
    // Shown as a dot.
    bool hasUnsavedChanges{};
};

// A row of tabs with a button for a new one. They share the space evenly. What a tab contains is up to the
// program, which shows the tabs again after every change.
class TabStrip
{
public:
    // The numbers are the places of the tabs.
    struct Actions
    {
        std::function<void(size_t)> activate;
        std::function<void(size_t)> close;
        std::function<void()> openNew;
    };

    TabStrip(Actions actions, IconProvider& icons, ErrorReporter& errors);
    TabStrip(const TabStrip&) = delete;
    TabStrip& operator=(const TabStrip&) = delete;

    [[nodiscard]] const winrt::Microsoft::UI::Xaml::Controls::Grid& Element() const noexcept;
    void Show(const std::vector<TabHeader>& tabs);
    // For the tooltip of the button. Empty for none.
    void NewTabShortcut(std::wstring_view keys) const;
    // For what is dragged over the strip. Empty beside the tabs.
    [[nodiscard]] std::optional<size_t> TabAt(
        winrt::Microsoft::UI::Xaml::DragEventArgs const& position) const;
    [[nodiscard]] winrt::Microsoft::UI::Xaml::FrameworkElement ElementOf(size_t tab) const;

private:
    struct Header
    {
        winrt::Microsoft::UI::Xaml::Controls::Grid element;
        winrt::Microsoft::UI::Xaml::Controls::Button button;
        winrt::Microsoft::UI::Xaml::Controls::Border plate;
        winrt::Microsoft::UI::Xaml::Controls::Image icon{nullptr};
        winrt::Microsoft::UI::Xaml::Controls::TextBlock name{nullptr};
        winrt::Microsoft::UI::Xaml::Shapes::Ellipse unsaved;
    };

    [[nodiscard]] Header CreateHeader(size_t index);
    void Resize(size_t count);

    std::shared_ptr<const Actions> m_actions;
    ErrorReporter& m_errors;
    winrt::Microsoft::UI::Xaml::Controls::Grid m_strip;
    winrt::Microsoft::UI::Xaml::Controls::Button m_newTab;
    std::vector<Header> m_headers;
};

} // namespace slipway
