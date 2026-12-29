#pragma once

#include "Slipway.Core/Domain/Result.h"
#include "Slipway.Core/Settings/Settings.h"
#include "Slipway/Composition/ErrorReporter.h"

namespace slipway
{

enum class SaveTime
{
    // After a moment, so that dragging a slider does not write a file for every step.
    Soon,
    // For what changes all the time and matters little, such as open documents.
    Later,
};

// The settings of a running program, as far as Slipway knows them. Use it only on the UI thread.
class UserSettings
{
public:
    explicit UserSettings(ErrorReporter& errors);
    virtual ~UserSettings() = default;
    UserSettings(const UserSettings&) = delete;
    UserSettings& operator=(const UserSettings&) = delete;

    [[nodiscard]] const Settings& Current() const noexcept;
    void Change(const std::function<void(Settings&)>& change, SaveTime time = SaveTime::Soon);
    // Saves changes that are still waiting. Call it before the program ends.
    void SaveNow();

protected:
    [[nodiscard]] virtual Settings& Shared() noexcept = 0;
    [[nodiscard]] virtual const Settings& Shared() const noexcept = 0;
    [[nodiscard]] virtual std::optional<FileError> Write() = 0;

    void ReportUnread(const FileError& error);
    void SaveLater(SaveTime time);

private:
    ErrorReporter& m_errors;
    bool m_hasUnsavedChanges{};
    // False if the file could not be read, for example because it was in use. The default values must not
    // replace what the user has chosen.
    bool m_mayReplaceFile{true};
    winrt::Microsoft::UI::Dispatching::DispatcherQueueTimer m_saveTimer{nullptr};
};

// With the own settings of a program: Values contains the ones above as "shared", and Store has Load and
// Save.
template <typename Store, typename Values> class StoredSettings final : public UserSettings
{
public:
    StoredSettings(Store store, ErrorReporter& errors) : UserSettings{errors}, m_store{std::move(store)}
    {
        const Result<Values> values = m_store.Load();
        if (values.HasValue())
        {
            m_values = values.Value();
            // Without a file, everything still has to be written, also what nobody changes.
            if (!m_values.shared.isFirstStart)
            {
                m_saved = m_values;
            }
        }
        else
        {
            ReportUnread(values.Error());
        }
    }

    [[nodiscard]] const Values& Current() const noexcept
    {
        return m_values;
    }

    void Change(const std::function<void(Values&)>& change, SaveTime time = SaveTime::Soon)
    {
        change(m_values);
        SaveLater(time);
    }

private:
    Settings& Shared() noexcept override
    {
        return m_values.shared;
    }

    const Settings& Shared() const noexcept override
    {
        return m_values.shared;
    }

    std::optional<FileError> Write() override
    {
        std::optional<FileError> error = m_store.Save(m_values, m_saved ? &*m_saved : nullptr);
        if (!error)
        {
            m_saved = m_values;
        }
        return error;
    }

    Store m_store;
    Values m_values;
    // What the file contained when this window last read or wrote it. Empty while there is none.
    std::optional<Values> m_saved;
};

} // namespace slipway
