#include "pch.h"
#include "Pages/Pages.h"

#include "Slipway/Controls/CommandButton.h"
#include "Slipway/Controls/CommandMenu.h"
#include "Slipway/Controls/PanelFlyout.h"
#include "Slipway/Controls/RightClick.h"
#include "Slipway/Controls/SettingsCard.h"
#include "Slipway/Themes/ThemeResource.h"

using winrt::Windows::System::VirtualKey;
using winrt::Windows::System::VirtualKeyModifiers;

namespace example
{

using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;

namespace
{

slipway::Command CreateCommand(const wchar_t* name, slipway::IconName icon, VirtualKey key,
                               TextBlock const& result, bool isAvailable = true)
{
    return {.name = name,
            .shortcut = slipway::Shortcut{key, VirtualKeyModifiers::Control},
            .canExecute = [isAvailable] { return isAvailable; },
            .execute = [result, name] { result.Text(std::format(L"Chosen: {}", name)); },
            .isChecked = [] { return false; },
            .icon = icon};
}

slipway::Command CreateOption(const wchar_t* name, const std::shared_ptr<std::wstring>& active)
{
    return {.name = name,
            .canExecute = [] { return true; },
            .execute = [name, active] { *active = name; },
            .isChecked = [name, active] { return *active == name; }};
}

} // namespace

void ShowMenus(Panel const& page, Services& services)
{
    const auto card = slipway::AddCard(page, services.sections, L"Commands and menus", L"example.menus");
    const auto result = slipway::AddHint(
        card, L"A command has a name, an icon and a shortcut. Buttons and menus are made of it.");
    const std::vector commands{CreateCommand(L"Cut", Icon::Cut, VirtualKey::X, result),
                               CreateCommand(L"Copy", Icon::Copy, VirtualKey::C, result),
                               CreateCommand(L"Paste", Icon::Paste, VirtualKey::V, result, false)};
    StackPanel bar;
    bar.Orientation(Orientation::Horizontal);
    for (const slipway::Command& command : commands)
    {
        Button button;
        button.Style(slipway::ThemeResource<Style>(L"ToolbarButtonStyle"));
        slipway::ConnectCommandButton(button, command, services.icons, services.errors)();
        bar.Children().Append(button);
    }
    // Counts, to show that the panel is filled again each time.
    const auto panel = slipway::CreatePanelFlyout(
        [&services, times = std::make_shared<int>(0)](Flyout const& flyout) {
            StackPanel content;
            slipway::AddHint(content,
                             std::format(L"Opened {} times. It is filled again each time.", ++*times));
            slipway::AddButton(content, L"Close", services.errors, [weakFlyout = winrt::make_weak(flyout)] {
                if (const auto open = weakFlyout.get())
                {
                    open.Hide();
                }
            });
            flyout.Content(content);
        },
        L"Panel", services.errors);
    bar.Children().Append(slipway::CreatePanelButton(L"Open a panel", services.icons.Get(Icon::Files),
                                                     L"ToolbarButtonStyle", panel));
    card.Children().Append(bar);
    slipway::AddHint(card,
                     L"Ctrl+Shift+P finds the commands of this window by their names. Their shortcuts can "
                     L"be changed in the settings under mouse and keyboard.");

    const auto showMenu = [&services, commands, result, active = std::make_shared<std::wstring>(L"By name")](
                              FrameworkElement const& owner,
                              std::optional<winrt::Windows::Foundation::Point> position) {
        slipway::CommandMenu menu{services.icons, services.errors};
        menu.AddQuickActions(commands);
        menu.AddSeparator();
        menu.Add(CreateCommand(L"Undo", Icon::Undo, VirtualKey::Z, result));
        menu.AddOptions(L"Sort", Icon::Files,
                        {{CreateOption(L"By name", active), CreateOption(L"By size", active)}});
        menu.Show(owner, position);
    };
    const auto open = slipway::AddButton(card, L"Open a menu", services.errors, [] {});
    open.Click([&services, showMenu, weakButton = winrt::make_weak(open)](auto&&, auto&&) {
        services.errors.Guard(L"Menu", [&] {
            if (const auto button = weakButton.get())
            {
                showMenu(button, std::nullopt);
            }
        });
    });
    card.Background(Media::SolidColorBrush{winrt::Microsoft::UI::Colors::Transparent()});
    slipway::OnMenuRequested(card, services.errors,
                             [showMenu, weakCard = winrt::make_weak(card)](
                                 auto&&, std::optional<winrt::Windows::Foundation::Point> position) {
                                 if (const auto element = weakCard.get())
                                 {
                                     showMenu(element, position);
                                 }
                             });
    slipway::AddHint(card, L"A right click on this card opens it as well.");
}

} // namespace example
