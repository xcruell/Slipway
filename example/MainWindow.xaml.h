#pragma once

#include <winrt/Slipway.h>

#include "MainWindow.g.h"

#include "Services.h"
#include "Slipway/Commands/WindowCommands.h"
#include "Slipway/Controls/Slipway.TopicsPage.xaml.h"
#include "Slipway/Themes/DesktopGlass.h"
#include "Slipway/Window/WindowFrame.h"

namespace winrt::Example::implementation
{

// Shows what Slipway offers: one topic for each group of parts, and the settings that every program gets.
struct MainWindow : MainWindowT<MainWindow>
{
    // What a new window needs to take the place of this one.
    struct Takeover
    {
        slipway::WindowPlace place;
        std::function<void()> arrived;
    };

    MainWindow(example::Services& services, std::function<void()> changeLanguage,
               std::optional<Takeover> takeover);

    void InitializeComponent();

    [[nodiscard]] Takeover HandOver(std::function<void()> arrived);

private:
    void Finish();
    void AddCommands();
    // Asks about the first document that is not saved, and closes the window after the last one.
    [[nodiscard]] bool MayClose();
    void ToggleSettings();
    void SearchCommands();
    void SwitchLightAndDark();
    void ShowNotice();
    void ShowExamples();
    void ShowSettings();

    example::Services& m_services;
    std::function<void()> m_changeLanguage;
    std::optional<Takeover> m_takeover;
    bool m_isReplaced{};
    bool m_isShowingSettings{};
    std::unique_ptr<slipway::WindowFrame> m_frame;
    com_ptr<slipway::DesktopGlass> m_glass;
    com_ptr<Slipway::implementation::TopicsPage> m_page;
    Slipway::implementation::TopicsPage::Topic m_languageTopic{nullptr};
    event_token m_updatesChanged;
    std::unique_ptr<slipway::WindowCommands> m_commands;
};

} // namespace winrt::Example::implementation
