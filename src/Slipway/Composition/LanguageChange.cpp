#include "pch.h"
#include "Slipway/Composition/LanguageChange.h"

#include "Slipway.Core/Language/Language.h"
#include "Slipway/Composition/ProgramLanguage.h"

namespace slipway
{

LanguageChange::LanguageChange(UserSettings& settings, ErrorReporter& errors) noexcept
    : m_settings{settings}, m_errors{errors}
{
}

void LanguageChange::Apply(Replace replace)
{
    // Not at once, because the button that was clicked belongs to the window that is replaced.
    Post([this, replace = std::move(replace)] {
        const Language& previous = CurrentLanguage();
        ApplyLanguage(m_settings.Current().language);
        if (&CurrentLanguage() == &previous)
        {
            return;
        }
        // Not while the new window is being drawn.
        m_replaced.push_back(replace([this] {
            Post([this] {
                // The program ends with its last window, which is always the new one.
                for (const auto& window : std::exchange(m_replaced, {}))
                {
                    window.Close();
                }
            });
        }));
    });
}

void LanguageChange::Post(std::function<void()> action)
{
    const auto dispatcher = winrt::Microsoft::UI::Dispatching::DispatcherQueue::GetForCurrentThread();
    WI_VERIFY(dispatcher.TryEnqueue(
        [&errors = m_errors, action = std::move(action)] { errors.Guard(L"Language", action); }));
}

} // namespace slipway
