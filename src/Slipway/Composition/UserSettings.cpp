#include "pch.h"
#include "Slipway/Composition/UserSettings.h"

#include "Slipway.Core/Language/Language.h"

namespace slipway
{

namespace
{

constexpr std::wstring_view ErrorContext = L"Settings";
constexpr std::chrono::milliseconds SoonDelay{400};
constexpr std::chrono::seconds LaterDelay{20};

} // namespace

UserSettings::UserSettings(ErrorReporter& errors) : m_errors{errors}
{
    m_saveTimer = winrt::Microsoft::UI::Dispatching::DispatcherQueue::GetForCurrentThread().CreateTimer();
    m_saveTimer.IsRepeating(false);
    m_saveTimer.Tick([this](auto&&, auto&&) { m_errors.Guard(ErrorContext, [&] { SaveNow(); }); });
}

const Settings& UserSettings::Current() const noexcept
{
    return Shared();
}

void UserSettings::Change(const std::function<void(Settings&)>& change, SaveTime time)
{
    change(Shared());
    SaveLater(time);
}

void UserSettings::ReportUnread(const FileError& error)
{
    // Nothing is left to protect in a damaged file.
    m_mayReplaceFile = error.code == ERROR_FILE_CORRUPT;
    m_errors.Report(ErrorContext, std::format(L"{}\n{}", CurrentTexts().settingsNotRead(), error.Message()));
}

void UserSettings::SaveLater(SaveTime time)
{
    m_hasUnsavedChanges = true;
    if (time == SaveTime::Soon)
    {
        m_saveTimer.Interval(SoonDelay);
        // Starting a running timer again extends it.
        m_saveTimer.Start();
    }
    else if (!m_saveTimer.IsRunning())
    {
        m_saveTimer.Interval(LaterDelay);
        m_saveTimer.Start();
    }
}

void UserSettings::SaveNow()
{
    m_saveTimer.Stop();
    if (!std::exchange(m_hasUnsavedChanges, false) || !m_mayReplaceFile)
    {
        return;
    }
    if (const std::optional<FileError> error = Write())
    {
        m_errors.Report(ErrorContext,
                        std::format(L"{}\n{}", CurrentTexts().settingsNotSaved(), error->Message()));
    }
}

} // namespace slipway
