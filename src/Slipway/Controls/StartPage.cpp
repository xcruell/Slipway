#include "pch.h"
#include "Slipway/Controls/StartPage.h"

#include "Slipway.Core/Domain/FolderPath.h"
#include "Slipway/Controls/StyledElements.h"
#include "Slipway/Themes/ThemeResource.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;
using ElementStyle = winrt::Microsoft::UI::Xaml::Style;

namespace
{

constexpr const wchar_t* ErrorContext = L"Start page";
constexpr size_t MostRecentFiles = 6;

StackPanel CreateRecentFiles(const StartPageContent& content, IconProvider& icons, ErrorReporter& errors)
{
    StackPanel list;
    list.HorizontalAlignment(HorizontalAlignment::Center);
    list.Width(ThemeResource<double>(L"RecentListWidth"));
    list.Children().Append(CreateText(content.recentTitle, L"TopicNameStyle"));
    for (const std::wstring& path : content.recentFiles | std::views::take(MostRecentFiles))
    {
        const std::wstring name = NameIn(path);
        StackPanel row;
        row.Orientation(Orientation::Horizontal);
        row.Spacing(ThemeResource<double>(L"RecentSpacing"));
        row.Children().Append(CreateIcon(icons.Get(content.fileIcon), L"RowIconSize"));
        row.Children().Append(CreateText(name, L"RecentNameStyle"));
        Button button;
        button.Style(ThemeResource<ElementStyle>(L"RecentButtonStyle"));
        button.Content(row);
        Automation::AutomationProperties::SetName(button, name);
        ToolTipService::SetToolTip(button, winrt::box_value(winrt::hstring{path}));
        button.Click([open = content.openRecent, path, &errors](auto&&, auto&&) {
            errors.Guard(ErrorContext, [&] { open(path); });
        });
        list.Children().Append(button);
    }
    return list;
}

} // namespace

FrameworkElement CreateStartPage(const StartPageContent& content, IconProvider& icons, ErrorReporter& errors)
{
    const double spacing = ThemeResource<double>(L"StartSpacing");
    StackPanel buttons;
    buttons.Orientation(Orientation::Horizontal);
    buttons.HorizontalAlignment(HorizontalAlignment::Center);
    buttons.Spacing(spacing);
    for (const StartPageContent::Action& action : content.actions)
    {
        Button button;
        button.Style(ThemeResource<ElementStyle>(L"DialogButtonStyle"));
        button.Content(winrt::box_value(action.name));
        button.Click(
            [run = action.run, &errors](auto&&, auto&&) { errors.Guard(ErrorContext, run); });
        buttons.Children().Append(button);
    }

    const auto title = CreateText(content.title, L"PageHeadingStyle");
    title.HorizontalAlignment(HorizontalAlignment::Center);
    const auto hint = CreateText(content.hint, L"SettingsTextStyle");
    hint.HorizontalAlignment(HorizontalAlignment::Center);
    StackPanel page;
    page.HorizontalAlignment(HorizontalAlignment::Center);
    page.VerticalAlignment(VerticalAlignment::Center);
    page.Spacing(spacing);
    page.Children().Append(CreateIcon(icons.Get(content.logo), L"StartIconSize"));
    page.Children().Append(title);
    page.Children().Append(hint);
    page.Children().Append(buttons);
    if (!content.recentFiles.empty())
    {
        page.Children().Append(CreateRecentFiles(content, icons, errors));
    }
    return page;
}

} // namespace slipway
