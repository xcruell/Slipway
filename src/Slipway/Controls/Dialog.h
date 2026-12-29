#pragma once

#include "Slipway/Composition/ErrorReporter.h"

namespace slipway
{

// A dialog in the design of the program, for the window that owner belongs to. The names of its buttons are
// still missing.
[[nodiscard]] winrt::Microsoft::UI::Xaml::Controls::ContentDialog BuildDialog(
    winrt::Microsoft::UI::Xaml::FrameworkElement const& owner, std::wstring_view title,
    winrt::Windows::Foundation::IInspectable const& content);

// Enter then cancels until the user has moved to another button. For questions in which a mistake costs
// something.
void StartAtCloseButton(winrt::Microsoft::UI::Xaml::Controls::ContentDialog const& dialog);

// Shows one dialog after the other, because XAML fails for a second one at the same time. Every dialog of
// the program has to use it. Use it only on the UI thread.
class DialogQueue
{
public:
    using Dialog = winrt::Microsoft::UI::Xaml::Controls::ContentDialog;
    // Gets the button that was chosen.
    using ClosedAction =
        std::function<void(winrt::Microsoft::UI::Xaml::Controls::ContentDialogResult chosen)>;

    explicit DialogQueue(ErrorReporter& errors) noexcept;
    DialogQueue(const DialogQueue&) = delete;
    DialogQueue& operator=(const DialogQueue&) = delete;

    // This object has to outlive the window.
    void Show(Dialog const& dialog, ClosedAction closed);
    // In front of the one that is open. That one disappears meanwhile, and returns as it was.
    void ShowInFront(Dialog const& dialog, ClosedAction closed);
    [[nodiscard]] bool IsShowing() const noexcept;
    // Call it when the window closes, because waiting dialogs cannot be shown any more.
    void Clear() noexcept;

private:
    winrt::fire_and_forget ShowNext();

    ErrorReporter& m_errors;
    std::vector<std::pair<Dialog, ClosedAction>> m_waiting;
    // The one that is open.
    winrt::weak_ref<Dialog> m_shown;
    bool m_isShowing{};
    bool m_isInterrupted{};
};

// Shows a dialog with fields. Enter does the same as the primary button. accept checks the input and returns
// false to keep the dialog open. confirmed runs after closing, unless the user has cancelled.
void ShowForm(winrt::Microsoft::UI::Xaml::Controls::ContentDialog const& dialog, std::function<bool()> accept,
              std::function<void()> confirmed, DialogQueue& dialogs, ErrorReporter& errors);

} // namespace slipway
