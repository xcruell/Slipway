#include "pch.h"
#include "Slipway/Controls/Notices.h"

#include <winrt/Microsoft.UI.Xaml.Automation.Peers.h>

#include "Slipway.Core/Language/Language.h"
#include "Slipway/Controls/StyledElements.h"
#include "Slipway/Themes/ThemeResource.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;
using winrt::Microsoft::UI::Dispatching::DispatcherQueue;

namespace
{

constexpr const wchar_t* ErrorContext = L"Notices";

Button CreateNoticeButton(std::wstring_view name)
{
    Button button;
    button.Style(ThemeResource<Style>(L"NoticeButtonStyle"));
    button.Content(winrt::box_value(winrt::hstring{name}));
    return button;
}

Button CreatePauseButton(ProgressBar const& bar, std::function<void(bool)> pause, ErrorReporter& errors)
{
    const auto button = CreateNoticeButton(CurrentTexts().pause());
    button.Click(
        [pause = std::move(pause), bar, isPaused = false, &errors](auto const& sender, auto&&) mutable {
            errors.Guard(ErrorContext, [&] {
                isPaused = !isPaused;
                sender.template as<Button>().Content(
                    winrt::box_value(isPaused ? CurrentTexts().resume() : CurrentTexts().pause()));
                bar.ShowPaused(isPaused);
                pause(isPaused);
            });
        });
    return button;
}

void RemoveFrom(Panel const& panel, UIElement const& element)
{
    uint32_t index = 0;
    if (panel.Children().IndexOf(element, index))
    {
        panel.Children().RemoveAt(index);
    }
}

} // namespace

RunningWork::RunningWork(Notices& notices, std::weak_ptr<WorkCard> card) noexcept
    : m_notices{notices}, m_card{std::move(card)}
{
}

RunningWork::~RunningWork()
{
    if (const auto card = m_card.lock())
    {
        m_notices.Remove(card);
    }
}

void RunningWork::Report(std::optional<double> share, std::wstring_view detail) const
{
    const auto card = m_card.lock();
    if (!card)
    {
        return;
    }
    card->bar.IsIndeterminate(!share);
    if (share)
    {
        card->bar.Value(*share);
    }
    card->percent.Text(share ? std::format(L"{:.0f} %", *share * 100) : std::wstring{});
    card->detail.Text(detail);
    m_notices.Arrange(*card);
}

Notices::Notices(ErrorReporter& errors) : m_errors{errors} {}

void Notices::Connect(Grid const& surface, const wchar_t* margin)
{
    if (!m_panel)
    {
        m_panel = StackPanel{};
        m_panel.Style(ThemeResource<Style>(L"NoticesStyle"));
        // Follows the animation setting of Windows.
        Media::Animation::TransitionCollection transitions;
        transitions.Append(Media::Animation::AddDeleteThemeTransition{});
        transitions.Append(Media::Animation::RepositionThemeTransition{});
        m_panel.ChildrenTransitions(transitions);
        m_timer = DispatcherQueue::GetForCurrentThread().CreateTimer();
        m_timer.IsRepeating(false);
        m_timer.Tick([this](auto&&, auto&&) { m_errors.Guard(ErrorContext, [&] { Hide(); }); });
    }
    if (m_surface)
    {
        RemoveFrom(m_surface, m_panel);
    }
    m_surface = surface;
    m_panel.Margin(ThemeResource<Thickness>(margin));
    Grid::SetRowSpan(m_panel, std::max(1, static_cast<int32_t>(surface.RowDefinitions().Size())));
    Grid::SetColumnSpan(m_panel, std::max(1, static_cast<int32_t>(surface.ColumnDefinitions().Size())));
    surface.Children().Append(m_panel);
}

void Notices::Disconnect()
{
    Hide();
    while (!m_works.empty())
    {
        // A copy, because it removes the entry.
        const auto card = m_works.back();
        Remove(card);
    }
    RemoveFrom(m_surface, m_panel);
    // This object may live longer than XAML, its elements must not.
    m_surface = nullptr;
    m_panel = nullptr;
    m_timer = nullptr;
}

void Notices::Show(std::wstring_view text, std::optional<Action> action)
{
    Hide();
    StackPanel content;
    content.Orientation(Orientation::Horizontal);
    content.Spacing(ThemeResource<double>(L"NoticeSpacing"));
    const auto message = CreateText(text, L"NoticeTextStyle");
    Automation::AutomationProperties::SetLiveSetting(message,
                                                     Automation::Peers::AutomationLiveSetting::Polite);
    content.Children().Append(message);

    // Whoever needs more time to read can set that in Windows.
    auto duration = std::chrono::seconds{winrt::Windows::UI::ViewManagement::UISettings{}.MessageDuration()};
    if (action)
    {
        const auto button = CreateNoticeButton(action->name);
        button.Click([this, run = std::move(action->run)](auto&&, auto&&) {
            m_errors.Guard(ErrorContext, [&] {
                // A copy, because the button is gone after hiding.
                const auto chosen = run;
                Hide();
                chosen();
            });
        });
        content.Children().Append(button);
        constexpr std::chrono::seconds TimeToChoose{8};
        duration = std::max(duration, TimeToChoose);
    }
    m_notice = Border{};
    m_notice.Style(ThemeResource<Style>(L"NoticeStyle"));
    m_notice.Child(content);
    KeepWhileUsed(m_notice);
    m_panel.Children().Append(m_notice);
    m_panel.UpdateLayout();
    if (const auto peer = Automation::Peers::FrameworkElementAutomationPeer::CreatePeerForElement(message))
    {
        peer.RaiseAutomationEvent(Automation::Peers::AutomationEvents::LiveRegionChanged);
    }
    m_timer.Interval(duration);
    m_timer.Start();
}

void Notices::KeepWhileUsed(Border const& card) const
{
    // The card may still fade out while a new one is already waiting for its time.
    const auto wait = [this](auto const& sender, auto&&) {
        if (sender == m_notice)
        {
            m_timer.Stop();
        }
    };
    const auto goOn = [this](auto const& sender, auto&&) {
        if (sender == m_notice)
        {
            m_timer.Start();
        }
    };
    card.PointerEntered(wait);
    card.PointerExited(goOn);
    card.GotFocus(wait);
    card.LostFocus(goOn);
}

void Notices::Hide()
{
    if (m_notice)
    {
        m_timer.Stop();
        RemoveFrom(m_panel, std::exchange(m_notice, nullptr));
    }
}

std::unique_ptr<RunningWork> Notices::ShowWork(std::wstring_view name, std::function<void()> cancel,
                                               std::function<void(bool isPaused)> pause)
{
    const auto card = std::make_shared<WorkCard>();
    card->name = CreateText(name, L"NoticeTextStyle");
    card->percent = CreateText({}, L"NoticeDetailStyle");
    card->detail = CreateText({}, L"NoticeDetailStyle");
    card->bar.Style(ThemeResource<Style>(L"NoticeBarStyle"));
    card->bar.IsIndeterminate(true);
    Automation::AutomationProperties::SetName(card->bar, name);

    StackPanel text;
    if (cancel || pause)
    {
        text.Children().Append(CreateHeading(*card));
    }
    else
    {
        text.Children().Append(card->name);
    }
    text.Children().Append(card->bar);
    text.Children().Append(card->detail);
    ColumnDefinition buttonColumn;
    buttonColumn.Width(GridLengthHelper::Auto());
    Grid content;
    content.ColumnSpacing(ThemeResource<double>(L"NoticeSpacing"));
    content.ColumnDefinitions().Append(ColumnDefinition{});
    content.ColumnDefinitions().Append(buttonColumn);
    content.Children().Append(text);
    const StackPanel& buttons = card->buttons;
    buttons.Orientation(Orientation::Horizontal);
    buttons.Spacing(ThemeResource<double>(L"NoticeButtonSpacing"));
    buttons.HorizontalAlignment(HorizontalAlignment::Right);
    if (pause)
    {
        // Two buttons would leave too little space for the text beside them.
        for (int row = 0; row < 2; ++row)
        {
            RowDefinition definition;
            definition.Height(GridLengthHelper::Auto());
            content.RowDefinitions().Append(definition);
        }
        Grid::SetColumnSpan(text, 2);
        Grid::SetRow(buttons, 1);
        Grid::SetColumnSpan(buttons, 2);
        buttons.Children().Append(CreatePauseButton(card->bar, std::move(pause), m_errors));
    }
    else
    {
        Grid::SetColumn(buttons, 1);
    }
    content.Children().Append(buttons);
    if (cancel)
    {
        const auto button = CreateNoticeButton(CurrentTexts().cancel());
        button.Click([cancel = std::move(cancel), &errors = m_errors](auto const& sender, auto&&) {
            errors.Guard(ErrorContext, [&] {
                const auto pressed = sender.template as<Button>();
                pressed.IsEnabled(false);
                pressed.Content(winrt::box_value(CurrentTexts().cancelling()));
                cancel();
            });
        });
        buttons.Children().Append(button);
    }
    card->element.Style(ThemeResource<Style>(L"NoticeStyle"));
    card->element.Child(content);
    Arrange(*card);

    constexpr std::chrono::milliseconds Delay{400};
    card->delay = DispatcherQueue::GetForCurrentThread().CreateTimer();
    card->delay.Interval(Delay);
    card->delay.IsRepeating(false);
    card->delay.Tick([panel = m_panel, element = card->element, &errors = m_errors](auto&&, auto&&) {
        // Above the notice.
        errors.Guard(ErrorContext, [&] { panel.Children().InsertAt(0, element); });
    });
    card->delay.Start();
    m_works.push_back(card);
    return std::unique_ptr<RunningWork>{new RunningWork{*this, card}};
}

Grid Notices::CreateHeading(WorkCard& card)
{
    Primitives::ToggleButton details;
    details.Style(ThemeResource<Style>(L"SidebarSectionStyle"));
    details.Margin({});
    Automation::AutomationProperties::SetHeadingLevel(details,
                                                      Automation::Peers::AutomationHeadingLevel::None);
    Automation::AutomationProperties::SetName(details, CurrentTexts().showDetails());
    ToolTipService::SetToolTip(details, winrt::box_value(winrt::hstring{CurrentTexts().showDetails()}));
    details.Click([this](auto const& sender, auto&&) {
        m_errors.Guard(ErrorContext, [&] {
            ShowDetails(sender.template as<Primitives::ToggleButton>().IsChecked().Value());
        });
    });
    card.detailsSwitch = details;

    Grid heading;
    heading.ColumnSpacing(ThemeResource<double>(L"NoticeButtonSpacing"));
    heading.ColumnDefinitions().Append(ColumnDefinition{});
    int32_t column = 0;
    heading.Children().Append(card.name);
    for (const FrameworkElement& element :
         {card.percent.as<FrameworkElement>(), details.as<FrameworkElement>()})
    {
        ColumnDefinition definition;
        definition.Width(GridLengthHelper::Auto());
        heading.ColumnDefinitions().Append(definition);
        Grid::SetColumn(element, ++column);
        heading.Children().Append(element);
    }
    return heading;
}

void Notices::ShowDetails(bool isWanted)
{
    m_showsDetails = isWanted;
    for (const auto& card : m_works)
    {
        Arrange(*card);
    }
}

void Notices::Arrange(const WorkCard& card) const
{
    const auto show = [](UIElement const& element, bool isWanted) {
        element.Visibility(isWanted ? Visibility::Visible : Visibility::Collapsed);
    };
    const bool isOpen = m_showsDetails || !card.detailsSwitch;
    show(card.detail, isOpen && !card.detail.Text().empty());
    show(card.percent, !isOpen && !card.percent.Text().empty());
    show(card.buttons, isOpen);
    card.name.TextWrapping(isOpen ? TextWrapping::Wrap : TextWrapping::NoWrap);
    card.name.TextTrimming(isOpen ? TextTrimming::None : TextTrimming::CharacterEllipsis);
    card.element.Width(ThemeResource<double>(isOpen ? L"WorkCardWidth" : L"SmallWorkCardWidth"));
    if (card.detailsSwitch)
    {
        card.detailsSwitch.IsChecked(isOpen);
    }
}

void Notices::Remove(const std::shared_ptr<WorkCard>& card)
{
    card->delay.Stop();
    RemoveFrom(m_panel, card->element);
    std::erase(m_works, card);
}

} // namespace slipway
