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
    // 0xRRGGBB. Empty for the usual colors.
    std::optional<uint32_t> color{};
    // The place of its group in the list of groups. Tabs of the same one lie side by side.
    std::optional<size_t> group{};

    [[nodiscard]] bool operator==(const TabHeader&) const = default;
};

// Stands in front of its tabs.
struct TabGroupHeader
{
    std::wstring name;
    winrt::Microsoft::UI::Xaml::Media::ImageSource icon{nullptr};
    std::optional<uint32_t> color;
    // Then only the active tab is visible.
    bool isCollapsed{};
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
        // Only for programs with a menu for tabs. position is relative to owner, and empty if a key was used.
        using ShowMenu = std::function<void(size_t, winrt::Microsoft::UI::Xaml::FrameworkElement const& owner,
                                            std::optional<winrt::Windows::Foundation::Point> position)>;
        ShowMenu showMenu;
        // Only for programs with groups. The numbers are the places of the groups.
        std::function<void(size_t)> toggleGroup;
        ShowMenu showGroupMenu;
    };

    TabStrip(Actions actions, IconProvider& icons, ErrorReporter& errors);
    TabStrip(const TabStrip&) = delete;
    TabStrip& operator=(const TabStrip&) = delete;

    [[nodiscard]] const winrt::Microsoft::UI::Xaml::Controls::Grid& Element() const noexcept;
    void Show(const std::vector<TabHeader>& tabs, const std::vector<TabGroupHeader>& groups = {});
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
        // The color that the user has chosen.
        winrt::Microsoft::UI::Xaml::Controls::Border tint;
        // Connects the tabs of a group.
        winrt::Microsoft::UI::Xaml::Controls::Border line;
        winrt::Microsoft::UI::Xaml::Controls::Border plate;
        winrt::Microsoft::UI::Xaml::Controls::Image icon{nullptr};
        winrt::Microsoft::UI::Xaml::Controls::TextBlock name{nullptr};
        winrt::Microsoft::UI::Xaml::Shapes::Ellipse unsaved;
    };

    struct GroupHeader
    {
        winrt::Microsoft::UI::Xaml::Controls::Button button;
        winrt::Microsoft::UI::Xaml::Controls::Border tint;
        winrt::Microsoft::UI::Xaml::Controls::Image icon{nullptr};
        winrt::Microsoft::UI::Xaml::Controls::TextBlock name{nullptr};
        // Of its tabs, while they are not visible.
        winrt::Microsoft::UI::Xaml::Controls::TextBlock count{nullptr};
    };
    // What lies in one column.
    struct Column
    {
        bool isGroup{};
        size_t index{};

        [[nodiscard]] bool operator==(const Column&) const = default;
    };

    [[nodiscard]] Header CreateHeader(size_t index);
    [[nodiscard]] GroupHeader CreateGroupHeader(size_t index);
    void Fill(const Header& header, const TabHeader& tab, const TabGroupHeader* group) const;
    void Fill(const GroupHeader& header, const TabGroupHeader& group, size_t tabs) const;
    [[nodiscard]] static std::vector<Column> ArrangeColumns(const std::vector<TabHeader>& tabs,
                                                            const std::vector<TabGroupHeader>& groups);
    [[nodiscard]] winrt::Microsoft::UI::Xaml::FrameworkElement ElementOf(const Column& column) const;
    void Apply(std::vector<Column> columns);
    // Lets everything glide from where it was.
    void Move(std::vector<Column> columns, const std::vector<TabHeader>& tabs);

    std::shared_ptr<const Actions> m_actions;
    ErrorReporter& m_errors;
    winrt::Microsoft::UI::Xaml::Controls::Grid m_strip;
    winrt::Microsoft::UI::Xaml::Controls::Button m_newTab;
    std::vector<Header> m_headers;
    std::vector<GroupHeader> m_groups;
    // What is visible at the moment.
    std::vector<TabHeader> m_tabs;
    std::vector<Column> m_columns;
};

} // namespace slipway
