#pragma once

#include "Slipway/Composition/ErrorReporter.h"
#include "Slipway/Themes/IconProvider.h"
#include "Slipway/Commands/Command.h"

namespace slipway
{

// Builds a menu in the design of the program. The chosen command runs after the menu has closed, so that it
// can show something of its own and the focus is back where it was.
class CommandMenu
{
public:
    CommandMenu(IconProvider& icons, ErrorReporter& errors);

    void AddQuickActions(const std::vector<Command>& commands);
    void Add(const Command& command);
    // For commands that make no sense at all for some targets.
    void AddIfAvailable(const Command& command);
    // Options, of which the active one is marked. Groups are separated by a line.
    void AddOptions(const std::wstring& name, IconName icon, const std::vector<std::vector<Command>>& groups);
    // Shows a line if entries follow.
    void AddSeparator();

    using Element = winrt::Microsoft::UI::Xaml::Controls::MenuFlyoutItemBase;
    // For menus that arrange their entries themselves.
    [[nodiscard]] winrt::Microsoft::UI::Xaml::Controls::MenuFlyoutItem CreateEntry(
        const Command& command) const;
    // An entry that opens more of them.
    [[nodiscard]] winrt::Microsoft::UI::Xaml::Controls::MenuFlyoutSubItem CreateGroup(
        const std::wstring& name, winrt::Microsoft::UI::Xaml::Media::ImageSource const& image) const;
    [[nodiscard]] winrt::Microsoft::UI::Xaml::Controls::MenuFlyoutSubItem CreateOptions(
        const std::wstring& name, IconName icon, const std::vector<std::vector<Command>>& groups) const;
    [[nodiscard]] static winrt::Microsoft::UI::Xaml::Controls::MenuFlyoutSeparator CreateSeparator();
    void Append(Element const& item);
    // Replaces everything from this position on. Entries that stay keep their state, also while the menu is
    // open.
    void Arrange(uint32_t first, const std::vector<Element>& items);
    [[nodiscard]] uint32_t Size() const;

    // position is relative to owner. Without it, the menu appears below owner.
    void Show(winrt::Microsoft::UI::Xaml::FrameworkElement const& owner,
              std::optional<winrt::Windows::Foundation::Point> position);

private:
    [[nodiscard]] std::function<void()> Choose(const Command& command) const;

    IconProvider& m_icons;
    ErrorReporter& m_errors;
    winrt::Microsoft::UI::Xaml::Controls::MenuFlyout m_menu;
    // Shared with the event handlers, because the menu lives longer than this object.
    std::shared_ptr<std::optional<Command>> m_chosen{std::make_shared<std::optional<Command>>()};
    bool m_needsSeparator{};
};

} // namespace slipway
