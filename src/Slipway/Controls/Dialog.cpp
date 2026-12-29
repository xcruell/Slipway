#include "pch.h"
#include "Slipway/Controls/Dialog.h"

#include "Slipway/Themes/ThemeResource.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;

ContentDialog BuildDialog(FrameworkElement const& owner, std::wstring_view title,
                          winrt::Windows::Foundation::IInspectable const& content)
{
    ContentDialog dialog;
    dialog.XamlRoot(owner.XamlRoot());
    dialog.RequestedTheme(owner.ActualTheme());
    dialog.Style(ThemeResource<Style>(L"DialogStyle"));
    dialog.Title(winrt::box_value(winrt::hstring{title}));
    dialog.Content(content);
    dialog.PrimaryButtonStyle(ThemeResource<Style>(L"DialogButtonStyle"));
    dialog.SecondaryButtonStyle(ThemeResource<Style>(L"DialogButtonStyle"));
    dialog.CloseButtonStyle(ThemeResource<Style>(L"DialogButtonStyle"));
    return dialog;
}

void StartAtCloseButton(ContentDialog const& dialog)
{
    dialog.Opened([](ContentDialog const& sender, auto&&) {
        // The last element that the tab key reaches.
        if (const auto button = Input::FocusManager::FindLastFocusableElement(sender).try_as<Control>())
        {
            button.Focus(FocusState::Programmatic);
        }
    });
}

DialogQueue::DialogQueue(ErrorReporter& errors) noexcept : m_errors{errors} {}

void DialogQueue::Show(Dialog const& dialog, ClosedAction closed)
{
    m_waiting.emplace_back(dialog, std::move(closed));
    if (!m_isShowing)
    {
        ShowNext();
    }
}

void DialogQueue::ShowInFront(Dialog const& dialog, ClosedAction closed)
{
    const auto shown = m_shown.get();
    if (!m_isShowing || !shown)
    {
        Show(dialog, std::move(closed));
        return;
    }
    m_waiting.emplace(m_waiting.begin(), dialog, std::move(closed));
    m_isInterrupted = true;
    shown.Hide();
}

bool DialogQueue::IsShowing() const noexcept
{
    return m_isShowing;
}

void DialogQueue::Clear() noexcept
{
    m_waiting.clear();
}

winrt::fire_and_forget DialogQueue::ShowNext()
{
    m_isShowing = true;
    while (!m_waiting.empty())
    {
        const auto [dialog, closed] = m_waiting.front();
        m_waiting.erase(m_waiting.begin());
        m_shown = dialog;
        m_isInterrupted = false;
        try
        {
            const ContentDialogResult chosen = co_await dialog.ShowAsync();
            m_shown = nullptr;
            if (m_isInterrupted)
            {
                m_waiting.emplace(m_waiting.begin() + 1, dialog, closed);
                continue;
            }
            closed(chosen);
        }
        catch (...)
        {
            m_errors.ReportCurrentException(L"Dialog");
        }
    }
    m_isShowing = false;
}

void ShowForm(ContentDialog const& dialog, std::function<bool()> accept, std::function<void()> confirmed,
              DialogQueue& dialogs, ErrorReporter& errors)
{
    constexpr const wchar_t* ErrorContext = L"Dialog";
    dialog.PrimaryButtonClick([accept, &errors](auto&&, ContentDialogButtonClickEventArgs const& args) {
        errors.Guard(ErrorContext, [&] { args.Cancel(!accept()); });
    });
    // WinUI would give a default button its own look, so Enter is handled here.
    const auto isConfirmed = std::make_shared<bool>(false);
    dialog.Content().as<UIElement>().KeyDown([accept, isConfirmed, weakDialog = winrt::make_weak(dialog),
                                              &errors](auto&&, Input::KeyRoutedEventArgs const& args) {
        errors.Guard(ErrorContext, [&] {
            const auto open = weakDialog.get();
            if (open && args.Key() == winrt::Windows::System::VirtualKey::Enter)
            {
                args.Handled(true);
                *isConfirmed = accept();
                if (*isConfirmed)
                {
                    open.Hide();
                }
            }
        });
    });
    dialogs.Show(dialog, [isConfirmed, confirmed = std::move(confirmed)](ContentDialogResult chosen) {
        if (chosen == ContentDialogResult::Primary || *isConfirmed)
        {
            confirmed();
        }
    });
}

} // namespace slipway
