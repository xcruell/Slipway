#include "pch.h"
#include "Slipway/Controls/CommandMenu.h"

#include "Slipway/Controls/CommandButton.h"
#include "Slipway.Core/Language/Language.h"
#include "Slipway/Themes/ThemeResource.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;
using winrt::Windows::System::VirtualKey;

namespace
{

constexpr const wchar_t* ErrorContext = L"Menu";

// The menu itself moves the focus up and down. Inside of the row, the buttons are reached to the left and
// right.
void EnableArrowKeys(MenuFlyoutItem const& row, StackPanel const& buttons, ErrorReporter& errors)
{
    row.GotFocus([buttons, &errors](winrt::Windows::Foundation::IInspectable const& sender,
                                    RoutedEventArgs const& args) {
        errors.Guard(ErrorContext, [&] {
            if (args.OriginalSource() == sender)
            {
                if (const auto first =
                        Input::FocusManager::FindFirstFocusableElement(buttons).try_as<Control>())
                {
                    // Shows the focus only if the user is working with the keyboard.
                    first.Focus(FocusState::Programmatic);
                }
            }
        });
    });
    buttons.XYFocusKeyboardNavigation(Input::XYFocusKeyboardNavigationMode::Enabled);
}

IconElement ShowImage(Media::ImageSource const& image)
{
    ImageIcon element;
    element.Source(image);
    return element;
}

} // namespace

CommandMenu::CommandMenu(IconProvider& icons, ErrorReporter& errors) : m_icons{icons}, m_errors{errors}
{
    m_menu.Closed([chosen = m_chosen, &errors](auto&&, auto&&) {
        errors.Guard(ErrorContext, [&] {
            if (const auto command = std::exchange(*chosen, std::nullopt))
            {
                command->Run();
            }
        });
    });
}

void CommandMenu::AddQuickActions(const std::vector<Command>& commands)
{
    StackPanel buttons;
    buttons.Orientation(Orientation::Horizontal);
    for (const Command& command : commands)
    {
        Button button;
        button.Style(ThemeResource<Style>(L"ToolbarButtonStyle"));
        Command chosen = command;
        chosen.execute = [choose = Choose(command), menu = winrt::make_weak(m_menu)] {
            choose();
            if (const auto target = menu.get())
            {
                target.Hide();
            }
        };
        ConnectCommandButton(button, std::move(chosen), m_icons, m_errors)();
        buttons.Children().Append(button);
    }
    MenuFlyoutItem row;
    row.Style(ThemeResource<Style>(L"MenuQuickActionsStyle"));
    row.Tag(buttons);
    Automation::AutomationProperties::SetName(row, CurrentTexts().quickActions());
    EnableArrowKeys(row, buttons, m_errors);
    Append(row);
}

void CommandMenu::Add(const Command& command)
{
    Append(CreateEntry(command));
}

MenuFlyoutItem CommandMenu::CreateEntry(const Command& command) const
{
    // Options show a mark, and have no place for an icon.
    const bool isChecked = command.isChecked();
    MenuFlyoutItem item = isChecked ? ToggleMenuFlyoutItem{}.as<MenuFlyoutItem>() : MenuFlyoutItem{};
    item.Style(ThemeResource<Style>(isChecked ? L"MenuOptionStyle" : L"MenuItemStyle"));
    if (isChecked)
    {
        item.as<ToggleMenuFlyoutItem>().IsChecked(true);
    }
    item.Text(command.name);
    if (command.image || command.icon)
    {
        item.Icon(ShowImage(command.image ? command.image : m_icons.Get(*command.icon)));
    }
    if (command.shortcut)
    {
        item.KeyboardAcceleratorTextOverride(command.shortcut->Text());
    }
    item.IsEnabled(command.canExecute());
    item.Click([choose = Choose(command)](auto&&, auto&&) { choose(); });
    return item;
}

void CommandMenu::AddIfAvailable(const Command& command)
{
    if (command.canExecute())
    {
        Add(command);
    }
}

void CommandMenu::AddOptions(const std::wstring& name, IconName icon,
                             const std::vector<std::vector<Command>>& groups)
{
    Append(CreateOptions(name, icon, groups));
}

MenuFlyoutSubItem CommandMenu::CreateGroup(const std::wstring& name, Media::ImageSource const& image) const
{
    MenuFlyoutSubItem group;
    group.Style(ThemeResource<Style>(L"MenuSubItemStyle"));
    group.Text(name);
    if (image)
    {
        group.Icon(ShowImage(image));
    }
    return group;
}

MenuFlyoutSubItem CommandMenu::CreateOptions(const std::wstring& name, IconName icon,
                                             const std::vector<std::vector<Command>>& groups) const
{
    const MenuFlyoutSubItem parent = CreateGroup(name, m_icons.Get(icon));
    for (const auto& group : groups)
    {
        if (parent.Items().Size() > 0)
        {
            parent.Items().Append(CreateSeparator());
        }
        for (const Command& command : group)
        {
            ToggleMenuFlyoutItem option;
            option.Style(ThemeResource<Style>(L"MenuOptionStyle"));
            option.Text(command.name);
            option.IsChecked(command.isChecked());
            option.IsEnabled(command.canExecute());
            if (command.shortcut)
            {
                option.KeyboardAcceleratorTextOverride(command.shortcut->Text());
            }
            option.Click([choose = Choose(command)](auto&&, auto&&) { choose(); });
            parent.Items().Append(option);
        }
    }
    return parent;
}

MenuFlyoutSeparator CommandMenu::CreateSeparator()
{
    MenuFlyoutSeparator separator;
    separator.Style(ThemeResource<Style>(L"MenuSeparatorStyle"));
    return separator;
}

void CommandMenu::AddSeparator()
{
    m_needsSeparator = m_menu.Items().Size() > 0;
}

void CommandMenu::Append(MenuFlyoutItemBase const& item)
{
    if (std::exchange(m_needsSeparator, false))
    {
        m_menu.Items().Append(CreateSeparator());
    }
    m_menu.Items().Append(item);
}

void CommandMenu::Arrange(uint32_t first, const std::vector<Element>& items)
{
    const auto shown = m_menu.Items();
    const auto isWanted = [&](Element const& item) { return std::ranges::find(items, item) != items.end(); };
    uint32_t position = first;
    for (const Element& item : items)
    {
        while (position < shown.Size() && shown.GetAt(position) != item && !isWanted(shown.GetAt(position)))
        {
            shown.RemoveAt(position);
        }
        if (position == shown.Size() || shown.GetAt(position) != item)
        {
            shown.InsertAt(position, item);
        }
        ++position;
    }
    while (shown.Size() > position)
    {
        shown.RemoveAt(position);
    }
}

uint32_t CommandMenu::Size() const
{
    return m_menu.Items().Size();
}

std::function<void()> CommandMenu::Choose(const Command& command) const
{
    return [chosen = m_chosen, command] { *chosen = command; };
}

void CommandMenu::Show(FrameworkElement const& owner,
                       std::optional<winrt::Windows::Foundation::Point> position)
{
    Primitives::FlyoutShowOptions options;
    options.Placement(Primitives::FlyoutPlacementMode::BottomEdgeAlignedLeft);
    if (position)
    {
        options.Position(*position);
    }
    // Glass shows only what lies in the same window.
    const bool isInside = owner.XamlRoot().Size().Height >= ThemeResource<double>(L"MenuInsideMinHeight");
    m_menu.ShouldConstrainToRootBounds(isInside);
    m_menu.MenuFlyoutPresenterStyle(ThemeResource<Style>(isInside ? L"GlassMenuStyle" : L"MenuStyle"));
    m_menu.ShowAt(owner, options);
}

} // namespace slipway
