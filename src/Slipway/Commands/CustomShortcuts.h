#pragma once

#include "Slipway/Commands/Command.h"
#include "Slipway/Composition/UserSettings.h"

namespace slipway
{

// The shortcuts that the user has changed. Use it only on the UI thread.
class CustomShortcuts
{
public:
    using ChangedHandler = winrt::delegate<>;

    explicit CustomShortcuts(UserSettings& settings) noexcept;
    CustomShortcuts(const CustomShortcuts&) = delete;
    CustomShortcuts& operator=(const CustomShortcuts&) = delete;

    // Gives the command the shortcut of the user, or its standard.
    void Apply(Command& command) const;
    [[nodiscard]] bool IsChanged(CommandName command) const;
    // Without keys, the command has no shortcut any more.
    void Change(CommandName command, const KeyCombination& keys);
    void Reset(CommandName command);
    void ResetAll();

    // The commands have to be applied again.
    winrt::event_token Changed(ChangedHandler const& handler);
    void Changed(winrt::event_token const& token) noexcept;

private:
    UserSettings& m_settings;
    winrt::event<ChangedHandler> m_changed;
};

} // namespace slipway
