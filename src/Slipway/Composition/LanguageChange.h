#pragma once

#include "Slipway/Composition/UserSettings.h"

namespace slipway
{

// Texts on the screen do not change, so a new window in the chosen language takes the place of the old one.
// Lives as long as the program. Use it only on the UI thread.
class LanguageChange
{
public:
    // Opens a new window where the old one is, and returns the old one, which is closed later. arrived has to
    // run when the new one is visible (WindowFrame::TakePlace).
    using Replace = std::function<winrt::Microsoft::UI::Xaml::Window(std::function<void()> arrived)>;

    LanguageChange(UserSettings& settings, ErrorReporter& errors) noexcept;
    LanguageChange(const LanguageChange&) = delete;
    LanguageChange& operator=(const LanguageChange&) = delete;

    // Call it after the setting has changed. Does nothing if the texts stay the same.
    void Apply(Replace replace);

private:
    void Post(std::function<void()> action);

    UserSettings& m_settings;
    ErrorReporter& m_errors;
    // Still visible until the new window is.
    std::vector<winrt::Microsoft::UI::Xaml::Window> m_replaced;
};

} // namespace slipway
