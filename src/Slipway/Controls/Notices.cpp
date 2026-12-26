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
    card->detail.Text(detail);
    card->detail.Visibility(detail.empty() ? Visibility::Collapsed : Visibility::Visible);
}

Notices::Notices(ErrorReporter& errors) : m_errors{errors} {}

void Notices::Connect(Grid const& surface)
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

std::unique_ptr<RunningWork> Notices::ShowWork(std::wstring_view name, std::function<void()> cancel)
{
    const auto card = std::make_shared<WorkCard>();
    card->detail = CreateText({}, L"NoticeDetailStyle");
    card->bar.Style(ThemeResource<Style>(L"NoticeBarStyle"));
    card->bar.IsIndeterminate(true);
    Automation::AutomationProperties::SetName(card->bar, name);

    StackPanel text;
    text.Children().Append(CreateText(name, L"NoticeTextStyle"));
    text.Children().Append(card->bar);
    text.Children().Append(card->detail);
    ColumnDefinition buttonColumn;
    buttonColumn.Width(GridLengthHelper::Auto());
    Grid content;
    content.ColumnSpacing(ThemeResource<double>(L"NoticeSpacing"));
    content.ColumnDefinitions().Append(ColumnDefinition{});
    content.ColumnDefinitions().Append(buttonColumn);
    content.Children().Append(text);
    if (cancel)
    {
        const auto button = CreateNoticeButton(CurrentTexts().cancel());
        Grid::SetColumn(button, 1);
        button.Click([cancel = std::move(cancel), &errors = m_errors](auto const& sender, auto&&) {
            errors.Guard(ErrorContext, [&] {
                const auto pressed = sender.template as<Button>();
                pressed.IsEnabled(false);
                pressed.Content(winrt::box_value(CurrentTexts().cancelling()));
                cancel();
            });
        });
        content.Children().Append(button);
    }
    card->element.Style(ThemeResource<Style>(L"NoticeStyle"));
    card->element.Width(ThemeResource<double>(L"WorkCardWidth"));
    card->element.Child(content);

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

void Notices::Remove(const std::shared_ptr<WorkCard>& card)
{
    card->delay.Stop();
    RemoveFrom(m_panel, card->element);
    std::erase(m_works, card);
}

} // namespace slipway
