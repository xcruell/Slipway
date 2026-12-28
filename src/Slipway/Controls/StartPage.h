#pragma once

#include "Slipway/Composition/ErrorReporter.h"
#include "Slipway/Themes/IconProvider.h"

namespace slipway
{

struct StartPageContent
{
    struct Action
    {
        const wchar_t* name{};
        std::function<void()> run;
    };

    IconName logo;
    std::wstring_view title;
    std::wstring_view hint;
    std::vector<Action> actions;
    // The heading of the files, and the icon of each.
    std::wstring_view recentTitle;
    IconName fileIcon;
    // The newest first. Only some of them are shown, without any the heading is missing as well.
    std::vector<std::wstring> recentFiles;
    std::function<void(const std::wstring& path)> openRecent;
};

// What a window shows while no file is open. Its empty areas let the mouse through.
[[nodiscard]] winrt::Microsoft::UI::Xaml::FrameworkElement CreateStartPage(const StartPageContent& content,
                                                                           IconProvider& icons,
                                                                           ErrorReporter& errors);

} // namespace slipway
