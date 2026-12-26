#include "pch.h"
#include "Slipway/Controls/CommandButton.h"

#include "Slipway/Themes/ThemeResource.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;

std::function<void()> ConnectCommandButton(Button const& button, Command command, IconProvider& icons,
                                           ErrorReporter& errors)
{
    const double iconSize = ThemeResource<double>(L"ToolbarIconSize");
    Image image;
    image.Source(icons.Get(command.icon.value()));
    image.Width(iconSize);
    image.Height(iconSize);
    button.Content(image);

    DescribeCommandButton(button, command);
    button.Click(
        [command, &errors](auto&&, auto&&) { errors.Guard(command.name.c_str(), [&] { command.Run(); }); });
    return [button, command] { button.IsEnabled(command.canExecute()); };
}

void DescribeCommandButton(Button const& button, const Command& command)
{
    Automation::AutomationProperties::SetName(button, command.name);
    ToolTipService::SetToolTip(
        button,
        winrt::box_value(command.shortcut ? std::format(L"{} ({})", command.name, command.shortcut->Text())
                                          : command.name));
}

} // namespace slipway
