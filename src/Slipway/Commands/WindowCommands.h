#pragma once

#include "Slipway/Commands/CustomShortcuts.h"
#include "Slipway/Themes/IconProvider.h"

namespace slipway
{

// The commands of a window, whatever it shows, with their shortcuts and buttons. Belongs to the window. Use
// it only on the UI thread.
class WindowCommands
{
public:
    // surface contains everything in the window.
    WindowCommands(winrt::Microsoft::UI::Xaml::UIElement const& surface, CustomShortcuts& shortcuts,
                   IconProvider& icons, ErrorReporter& errors);
    ~WindowCommands();
    WindowCommands(const WindowCommands&) = delete;
    WindowCommands& operator=(const WindowCommands&) = delete;

    // The command needs an id. Its shortcut is the standard one. button may be null.
    void Add(Command command, winrt::Microsoft::UI::Xaml::Controls::Button const& button = nullptr);
    [[nodiscard]] const std::vector<Command>& All() const noexcept;

private:
    struct Entry
    {
        winrt::Microsoft::UI::Xaml::Controls::Button button{nullptr};
        winrt::Microsoft::UI::Xaml::Input::KeyboardAccelerator accelerator{nullptr};
    };

    void Apply(size_t index);

    winrt::Microsoft::UI::Xaml::UIElement m_surface;
    CustomShortcuts& m_shortcuts;
    IconProvider& m_icons;
    ErrorReporter& m_errors;
    std::vector<Command> m_commands;
    // In the same order.
    std::vector<Entry> m_entries;
    winrt::event_token m_changed;
};

} // namespace slipway
