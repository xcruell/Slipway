#pragma once

#include "App.xaml.g.h"

#include "MainWindow.xaml.h"
#include "Services.h"

namespace winrt::Example::implementation
{

struct App : AppT<App>
{
    App();

    void OnLaunched(Microsoft::UI::Xaml::LaunchActivatedEventArgs const&);

private:
    void OpenWindow(std::optional<MainWindow::Takeover> takeover);
    void ChangeLanguage();

    // Outlives the window.
    std::unique_ptr<example::Services> m_services;
    com_ptr<MainWindow> m_window;
};

} // namespace winrt::Example::implementation
