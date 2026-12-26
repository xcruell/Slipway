#include "pch.h"
#include "Slipway/Controls/CommandSearch.h"

#include <winrt/Microsoft.UI.Xaml.Automation.Peers.h>

#include "Slipway.Core/Domain/TextSearch.h"
#include "Slipway.Core/Language/Language.h"
#include "Slipway/Controls/StyledElements.h"
#include "Slipway/Themes/ThemeResource.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;
using winrt::Windows::System::VirtualKey;

namespace
{

constexpr const wchar_t* ErrorContext = L"Command search";
constexpr size_t MostResults = 8;

// The content of the dialog, which keeps it alive. Its elements do not.
class CommandSearch : public std::enable_shared_from_this<CommandSearch>
{
public:
    CommandSearch(std::vector<Command> commands, IconProvider& icons, ErrorReporter& errors)
        : m_commands{std::move(commands)}, m_icons{icons}, m_errors{errors}
    {
    }

    void Fill(ContentDialog const& dialog)
    {
        m_dialog = dialog;
        m_field.PlaceholderText(CurrentTexts().commandSearchHint());
        Automation::AutomationProperties::SetName(m_field, CurrentTexts().commandSearch());
        m_field.TextChanged([weakSelf = weak_from_this()](auto&&, auto&&) {
            if (const auto self = weakSelf.lock())
            {
                self->m_errors.Guard(ErrorContext, [&] { self->ShowResults(); });
            }
        });
        m_field.PreviewKeyDown([weakSelf = weak_from_this()](auto&&, Input::KeyRoutedEventArgs const& args) {
            if (const auto self = weakSelf.lock())
            {
                self->m_errors.Guard(ErrorContext, [&] { self->HandleKey(args); });
            }
        });
        m_results.Margin(ThemeResource<Thickness>(L"CommandSearchResultsMargin"));
        // The dialog keeps its size, however many results there are.
        m_results.Height(ThemeResource<double>(L"CommandSearchResultsHeight"));
        StackPanel content;
        content.Width(ThemeResource<double>(L"CommandSearchWidth"));
        content.Children().Append(m_field);
        content.Children().Append(m_results);
        dialog.Content(content);
        ShowResults();
    }

    [[nodiscard]] const std::optional<Command>& Chosen() const noexcept
    {
        return m_chosen;
    }

private:
    void ShowResults()
    {
        const winrt::hstring query = m_field.Text();
        std::vector<std::pair<int, const Command*>> matches;
        for (const Command& command : m_commands)
        {
            if (const auto rank = RankMatch(query, command.name))
            {
                matches.emplace_back(*rank, &command);
            }
        }
        std::ranges::stable_sort(matches, {}, [](const auto& match) { return match.first; });
        matches.resize(std::min(matches.size(), MostResults));

        m_results.Children().Clear();
        m_shown.clear();
        for (const auto& [rank, command] : matches)
        {
            m_shown.push_back(command);
            m_results.Children().Append(CreateResult(*command));
        }
        if (m_shown.empty())
        {
            m_results.Children().Append(CreateText(CurrentTexts().noCommandFound(), L"FormTextStyle"));
        }
        Select(0);
    }

    RadioButton CreateResult(const Command& command)
    {
        const auto name = CreateText(command.name, L"TopicNameStyle");
        const auto keys =
            CreateText(command.shortcut ? command.shortcut->Text() : std::wstring{}, L"SettingValueStyle");
        keys.HorizontalAlignment(HorizontalAlignment::Right);
        Grid content;
        content.ColumnSpacing(ThemeResource<double>(L"MenuColumnSpacing"));
        ColumnDefinition iconColumn;
        iconColumn.Width(GridLengthHelper::FromPixels(ThemeResource<double>(L"RowIconSize")));
        content.ColumnDefinitions().Append(iconColumn);
        content.ColumnDefinitions().Append(ColumnDefinition{});
        if (command.image || command.icon)
        {
            content.Children().Append(
                CreateIcon(command.image ? command.image : m_icons.Get(*command.icon), L"RowIconSize"));
        }
        Grid::SetColumn(name, 1);
        Grid::SetColumn(keys, 1);
        content.Children().Append(name);
        content.Children().Append(keys);

        RadioButton result;
        result.Style(ThemeResource<Style>(L"TopicStyle"));
        result.HorizontalContentAlignment(HorizontalAlignment::Stretch);
        result.Content(content);
        // The arrow keys move through the results from the text field.
        result.IsTabStop(false);
        Automation::AutomationProperties::SetName(result, command.name);
        result.Click([weakSelf = weak_from_this(), &command](auto&&, auto&&) {
            if (const auto self = weakSelf.lock())
            {
                self->m_errors.Guard(ErrorContext, [&] { self->Choose(command); });
            }
        });
        return result;
    }

    void HandleKey(Input::KeyRoutedEventArgs const& args)
    {
        const size_t count = m_shown.size();
        if (count == 0)
        {
            return;
        }
        switch (args.Key())
        {
        case VirtualKey::Down:
            Select((m_selected + 1) % count);
            break;
        case VirtualKey::Up:
            Select((m_selected + count - 1) % count);
            break;
        case VirtualKey::Enter:
            Choose(*m_shown[m_selected]);
            break;
        default:
            return;
        }
        args.Handled(true);
    }

    void Select(size_t index)
    {
        m_selected = index;
        if (index >= m_shown.size())
        {
            return;
        }
        m_results.Children().GetAt(static_cast<uint32_t>(index)).as<RadioButton>().IsChecked(true);
        // The focus stays in the text field, so a screen reader would not notice.
        if (const auto peer = Automation::Peers::FrameworkElementAutomationPeer::FromElement(m_field))
        {
            peer.RaiseNotificationEvent(Automation::Peers::AutomationNotificationKind::Other,
                                        Automation::Peers::AutomationNotificationProcessing::MostRecent,
                                        m_shown[index]->name, L"SelectedCommand");
        }
    }

    void Choose(const Command& command)
    {
        m_chosen = command;
        if (const auto dialog = m_dialog.get())
        {
            dialog.Hide();
        }
    }

    const std::vector<Command> m_commands;
    IconProvider& m_icons;
    ErrorReporter& m_errors;
    winrt::weak_ref<ContentDialog> m_dialog;
    TextBox m_field;
    StackPanel m_results;
    std::vector<const Command*> m_shown;
    size_t m_selected{};
    std::optional<Command> m_chosen;
};

} // namespace

void ShowCommandSearch(FrameworkElement const& owner, std::vector<Command> commands, DialogQueue& dialogs,
                       IconProvider& icons, ErrorReporter& errors)
{
    std::set<std::wstring> names;
    std::erase_if(commands, [&](const Command& command) {
        return !command.canExecute() || !names.insert(command.name).second;
    });
    const auto search = std::make_shared<CommandSearch>(std::move(commands), icons, errors);
    const auto dialog = BuildDialog(owner, CurrentTexts().commandSearch(), nullptr);
    dialog.CloseButtonText(CurrentTexts().cancel());
    search->Fill(dialog);
    dialogs.Show(dialog, [search](ContentDialogResult) {
        // Only now, because the command may show a dialog itself.
        if (search->Chosen())
        {
            search->Chosen()->Run();
        }
    });
}

} // namespace slipway
