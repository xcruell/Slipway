#include "pch.h"
#include "Slipway/Commands/WindowCommands.h"

#include "Slipway/Controls/CommandButton.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;

WindowCommands::WindowCommands(UIElement const& surface, CustomShortcuts& shortcuts, IconProvider& icons,
                               ErrorReporter& errors)
    : m_surface{surface}, m_shortcuts{shortcuts}, m_icons{icons}, m_errors{errors}
{
    m_changed = m_shortcuts.Changed([this] {
        m_errors.Guard(L"Shortcuts", [&] {
            for (size_t index = 0; index < m_commands.size(); ++index)
            {
                Apply(index);
            }
        });
    });
}

WindowCommands::~WindowCommands()
{
    m_shortcuts.Changed(m_changed);
}

void WindowCommands::Add(Command command, Button const& button)
{
    command.standardShortcut = command.shortcut;
    if (button)
    {
        // Always available, so there is nothing to update.
        static_cast<void>(ConnectCommandButton(button, command, m_icons, m_errors));
    }
    m_commands.push_back(std::move(command));
    m_entries.push_back({button});
    Apply(m_commands.size() - 1);
}

const std::vector<Command>& WindowCommands::All() const noexcept
{
    return m_commands;
}

void WindowCommands::Apply(size_t index)
{
    Command& command = m_commands[index];
    auto& [button, accelerator] = m_entries[index];
    m_shortcuts.Apply(command);
    if (button)
    {
        DescribeCommandButton(button, command);
    }
    const auto accelerators = m_surface.KeyboardAccelerators();
    uint32_t place = 0;
    if (accelerator && accelerators.IndexOf(accelerator, place))
    {
        accelerators.RemoveAt(place);
    }
    accelerator = nullptr;
    if (!command.shortcut)
    {
        return;
    }
    accelerator = Input::KeyboardAccelerator{};
    accelerator.Key(command.shortcut->key);
    accelerator.Modifiers(command.shortcut->modifiers);
    accelerator.Invoked([command, &errors = m_errors](auto&&, auto const& args) {
        args.Handled(true);
        errors.Guard(command.name.c_str(), [&] { command.Run(); });
    });
    accelerators.Append(accelerator);
}

} // namespace slipway
