#include "pch.h"
#include "Slipway/Settings/ShortcutsCard.h"

#include "Slipway.Core/Language/Language.h"
#include "Slipway/Commands/KeyNames.h"
#include "Slipway/Controls/SettingsCard.h"
#include "Slipway/Controls/StyledElements.h"
#include "Slipway/Themes/ThemeResource.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;
using winrt::Windows::System::VirtualKey;
using winrt::Windows::System::VirtualKeyModifiers;

namespace
{

constexpr const wchar_t* ErrorContext = L"Shortcuts";

KeyCombination KeysOf(const Shortcut& shortcut)
{
    return {static_cast<uint32_t>(shortcut.key), static_cast<uint32_t>(shortcut.modifiers)};
}

std::wstring Describe(const KeyCombination& keys)
{
    return DescribeKeys(static_cast<VirtualKeyModifiers>(keys.modifiers), static_cast<VirtualKey>(keys.key));
}

KeyCombination PressedWith(VirtualKey key)
{
    const auto modifier = [](int held, uint32_t flag) { return GetKeyState(held) < 0 ? flag : 0U; };
    return {static_cast<uint32_t>(key), modifier(VK_CONTROL, KeyCombination::Control) |
                                            modifier(VK_MENU, KeyCombination::Alt) |
                                            modifier(VK_SHIFT, KeyCombination::Shift)};
}

// One row for each command. Its elements do not keep it alive.
class ShortcutRows : public std::enable_shared_from_this<ShortcutRows>
{
public:
    ShortcutRows(std::function<std::vector<Command>()> read, std::vector<FixedShortcut> fixed,
                 CustomShortcuts& shortcuts, IconProvider& icons, ErrorReporter& errors)
        : m_read{std::move(read)}, m_fixed{std::move(fixed)}, m_shortcuts{shortcuts}, m_icons{icons},
          m_errors{errors}
    {
    }

    void AddTo(Panel const& card)
    {
        for (const Command& command : m_read())
        {
            // The others have keys that a view handles, such as the space bar.
            if (command.id && (!command.shortcut || command.shortcut->key != VirtualKey::None))
            {
                m_rows.push_back(CreateRow(command));
                card.Children().Append(m_rows.back().element);
            }
        }
        AddButton(card, CurrentTexts().resetShortcuts(), m_errors, [weakSelf = weak_from_this()] {
            if (const auto self = weakSelf.lock())
            {
                self->m_shortcuts.ResetAll();
                self->Update();
            }
        });
    }

    void Update()
    {
        m_reading.reset();
        m_asked.reset();
        const std::vector<Command> commands = m_read();
        for (const Row& row : m_rows)
        {
            const auto command = std::ranges::find(commands, row.command, &Command::id);
            FAIL_FAST_IF(command == commands.end());
            const std::wstring keys =
                command->shortcut ? command->shortcut->Text() : std::wstring{CurrentTexts().noShortcut()};
            row.keys.Content(winrt::box_value(keys));
            Automation::AutomationProperties::SetName(row.keys, std::format(L"{}: {}", row.name, keys));
            row.problem.Visibility(Visibility::Collapsed);
            // Keeps its place, so that all keys are in one line.
            const bool isChanged = m_shortcuts.IsChanged(row.command);
            row.reset.Opacity(isChanged ? 1 : 0);
            row.reset.IsEnabled(isChanged);
        }
    }

private:
    struct Row
    {
        CommandName command;
        std::wstring name;
        FrameworkElement element{nullptr};
        TextBlock problem{nullptr};
        Button keys{nullptr};
        Button reset{nullptr};
    };

    Row CreateRow(const Command& command)
    {
        Row row{.command = *command.id, .name = command.name};
        const auto name = CreateText(command.name, L"TopicNameStyle");
        name.TextWrapping(TextWrapping::Wrap);
        row.problem = CreateText({}, L"ProblemTextStyle");
        Automation::AutomationProperties::SetLiveSetting(row.problem,
                                                         Automation::Peers::AutomationLiveSetting::Polite);
        row.keys = Button{};
        row.keys.Style(ThemeResource<Style>(L"KeysButtonStyle"));
        row.reset = Button{};
        row.reset.Style(ThemeResource<Style>(L"ToolbarButtonStyle"));
        row.reset.Content(CreateIcon(m_icons.Get(Icon::Undo), L"ToolbarIconSize"));
        const wchar_t* const resetName = CurrentTexts().resetShortcut();
        Automation::AutomationProperties::SetName(row.reset, resetName);
        ToolTipService::SetToolTip(row.reset, winrt::box_value(resetName));

        Grid grid;
        grid.Margin(ThemeResource<Thickness>(L"ShortcutRowMargin"));
        grid.ColumnSpacing(ThemeResource<double>(L"ToolbarTextSpacing"));
        const auto add = [&](FrameworkElement const& element, GridLength width) {
            ColumnDefinition column;
            column.Width(width);
            grid.ColumnDefinitions().Append(column);
            Grid::SetColumn(element, static_cast<int32_t>(grid.Children().Size()));
            grid.Children().Append(element);
        };
        StackPanel text;
        text.VerticalAlignment(VerticalAlignment::Center);
        text.Children().Append(name);
        text.Children().Append(row.problem);
        add(text, GridLengthHelper::FromValueAndType(1, GridUnitType::Star));
        add(row.keys, GridLengthHelper::Auto());
        add(row.reset, GridLengthHelper::Auto());
        row.element = grid;
        Connect(row);
        return row;
    }

    void Connect(const Row& row)
    {
        const size_t index = m_rows.size();
        const auto guarded = [this](auto action) {
            return [weakSelf = weak_from_this(), action](auto&&, auto const& args) {
                if (const auto self = weakSelf.lock())
                {
                    self->m_errors.Guard(ErrorContext, [&] { action(*self, args); });
                }
            };
        };
        row.keys.Click(guarded([index](ShortcutRows& self, auto&&) { self.BeginReading(index); }));
        // Before the shortcuts that exist already.
        row.keys.PreviewKeyDown(guarded([index](ShortcutRows& self, Input::KeyRoutedEventArgs const& args) {
            if (self.m_reading == index)
            {
                self.ReadKey(self.m_rows[index], args);
            }
        }));
        row.keys.LostFocus(guarded([index](ShortcutRows& self, auto&&) {
            if (self.m_reading == index)
            {
                self.Update();
            }
        }));
        row.reset.Click(guarded([command = row.command](ShortcutRows& self, auto&&) {
            self.m_shortcuts.Reset(command);
            self.Update();
        }));
    }

    void BeginReading(size_t index)
    {
        Update();
        m_reading = index;
        m_rows[index].keys.Content(winrt::box_value(CurrentTexts().pressKeys()));
    }

    void ReadKey(const Row& row, Input::KeyRoutedEventArgs const& args)
    {
        const KeyCombination keys = PressedWith(args.Key());
        const bool isAlone = keys.modifiers == 0;
        if (isAlone && args.Key() == VirtualKey::Tab)
        {
            return;
        }
        args.Handled(true);
        if (isAlone && args.Key() == VirtualKey::Escape)
        {
            Update();
            return;
        }
        if (isAlone && args.Key() == VirtualKey::Delete)
        {
            m_shortcuts.Change(row.command, {});
            Update();
            return;
        }
        // The first one of several that are held together.
        constexpr VirtualKey Modifiers[]{
            VirtualKey::Control,     VirtualKey::Menu,         VirtualKey::Shift,
            VirtualKey::LeftControl, VirtualKey::RightControl, VirtualKey::LeftMenu,
            VirtualKey::RightMenu,   VirtualKey::LeftShift,    VirtualKey::RightShift};
        if (std::ranges::find(Modifiers, args.Key()) == std::end(Modifiers))
        {
            Choose(row, keys);
        }
    }

    void Choose(const Row& row, const KeyCombination& keys)
    {
        const Texts& texts = CurrentTexts();
        if (!CanBeShortcut(keys))
        {
            Tell(row, texts.shortcutUnusable());
            return;
        }
        const auto reserved = std::ranges::find_if(m_fixed, [&](const FixedShortcut& entry) {
            return std::ranges::find(entry.keys, keys) != entry.keys.end();
        });
        if (reserved != m_fixed.end())
        {
            Tell(row, texts.shortcutReserved(Describe(keys), reserved->name));
            return;
        }
        const std::vector<Command> commands = m_read();
        const auto owner = std::ranges::find_if(commands, [&](const Command& command) {
            return command.id && !(*command.id == row.command) && command.shortcut &&
                   KeysOf(*command.shortcut) == keys;
        });
        if (owner != commands.end())
        {
            // Pressing them once more is the confirmation.
            if (m_asked != keys)
            {
                m_asked = keys;
                Tell(row, texts.shortcutTaken(Describe(keys), owner->name));
                return;
            }
            m_shortcuts.Change(*owner->id, {});
        }
        m_shortcuts.Change(row.command, keys);
        Update();
    }

    static void Tell(const Row& row, std::wstring_view problem)
    {
        row.problem.Text(problem);
        row.problem.Visibility(Visibility::Visible);
    }

    std::function<std::vector<Command>()> m_read;
    std::vector<FixedShortcut> m_fixed;
    CustomShortcuts& m_shortcuts;
    IconProvider& m_icons;
    ErrorReporter& m_errors;
    std::vector<Row> m_rows;
    // The row that waits for keys.
    std::optional<size_t> m_reading;
    // Belongs to another command. The user knows that.
    std::optional<KeyCombination> m_asked;
};

} // namespace

void AddShortcutsCard(TopicsPage& page, CollapsibleSections& sections,
                      std::function<std::vector<Command>()> read, std::vector<FixedShortcut> fixed,
                      CustomShortcuts& shortcuts, IconProvider& icons, ErrorReporter& errors)
{
    const auto card = AddCard(page.Page(), sections, CurrentTexts().shortcuts(), L"settings.keys");
    AddHint(card, CurrentTexts().shortcutsHint());
    const auto rows = std::make_shared<ShortcutRows>(std::move(read), fixed, shortcuts, icons, errors);
    rows->AddTo(card);
    page.KeepUpdated([rows] { rows->Update(); });
    for (const FixedShortcut& entry : fixed)
    {
        const auto keys = CreateText(entry.text, L"SettingsTextStyle");
        keys.HorizontalAlignment(HorizontalAlignment::Right);
        Grid row;
        row.Children().Append(CreateText(entry.name, L"SettingsTextStyle"));
        row.Children().Append(keys);
        card.Children().Append(row);
    }
}

} // namespace slipway
