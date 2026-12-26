#pragma once

#include "Slipway/Themes/Icons.h"

namespace slipway
{

// Identifies a command, also in the settings file.
struct CommandName
{
    const wchar_t* text;

    [[nodiscard]] friend bool operator==(const CommandName& left, const CommandName& right) noexcept
    {
        return std::wstring_view{left.text} == right.text;
    }
};

struct Shortcut
{
    // None if the key is handled elsewhere.
    winrt::Windows::System::VirtualKey key;
    winrt::Windows::System::VirtualKeyModifiers modifiers{};
    // What the user sees in that case.
    std::wstring handledElsewhere;
    // Another key for the same, for example on the number pad.
    winrt::Windows::System::VirtualKey alternativeKey{winrt::Windows::System::VirtualKey::None};

    // As shown to the user.
    [[nodiscard]] std::wstring Text() const;
};

struct Command
{
    // Empty for actions that only one view offers, and for those of which there are many of the same kind.
    std::optional<CommandName> id;
    std::wstring name;
    std::optional<Shortcut> shortcut;
    std::function<bool()> canExecute;
    std::function<void()> execute;
    // Whether an option such as a sort order is active. Always false for simple actions.
    std::function<bool()> isChecked;
    // Shortcuts such as Ctrl+C and Del belong to text fields and dialogs while the user is there.
    bool isForContent{};
    // Empty for commands that never appear as a button or in a menu with icons.
    std::optional<IconName> icon;
    // Shown instead of icon, for what other programs offer.
    winrt::Microsoft::UI::Xaml::Media::ImageSource image{nullptr};
    // What CustomShortcuts returns to. Only for commands whose shortcut the user can change.
    std::optional<Shortcut> standardShortcut;

    // Does nothing if the command is not available at the moment.
    void Run() const;
};

} // namespace slipway
