#include "pch.h"
#include "Slipway/Commands/CustomShortcuts.h"

namespace slipway
{

using winrt::Windows::System::VirtualKey;
using winrt::Windows::System::VirtualKeyModifiers;

CustomShortcuts::CustomShortcuts(UserSettings& settings) noexcept : m_settings{settings} {}

void CustomShortcuts::Apply(Command& command) const
{
    command.shortcut = command.standardShortcut;
    const auto& shortcuts = m_settings.Current().shortcuts;
    const auto found = command.id ? std::ranges::find(shortcuts, command.id->text, &CustomShortcut::command)
                                  : shortcuts.end();
    if (found == shortcuts.end())
    {
        return;
    }
    // The settings file may contain anything.
    command.shortcut = CanBeShortcut(found->keys)
                           ? std::optional{Shortcut{static_cast<VirtualKey>(found->keys.key),
                                                    static_cast<VirtualKeyModifiers>(found->keys.modifiers)}}
                           : std::nullopt;
}

bool CustomShortcuts::IsChanged(CommandName command) const
{
    return std::ranges::any_of(m_settings.Current().shortcuts,
                               [&](const auto& entry) { return entry.command == command.text; });
}

void CustomShortcuts::Change(CommandName command, const KeyCombination& keys)
{
    m_settings.Change([&](Settings& settings) {
        std::erase_if(settings.shortcuts, [&](const auto& entry) { return entry.command == command.text; });
        settings.shortcuts.push_back({command.text, keys});
    });
    m_changed();
}

void CustomShortcuts::Reset(CommandName command)
{
    m_settings.Change([&](Settings& settings) {
        std::erase_if(settings.shortcuts, [&](const auto& entry) { return entry.command == command.text; });
    });
    m_changed();
}

void CustomShortcuts::ResetAll()
{
    m_settings.Change([](Settings& settings) { settings.shortcuts.clear(); });
    m_changed();
}

winrt::event_token CustomShortcuts::Changed(ChangedHandler const& handler)
{
    return m_changed.add(handler);
}

void CustomShortcuts::Changed(winrt::event_token const& token) noexcept
{
    m_changed.remove(token);
}

} // namespace slipway
