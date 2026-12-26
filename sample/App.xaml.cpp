#include "pch.h"
#include "App.xaml.h"

#include "MainWindow.xaml.h"

namespace winrt::Sample::implementation
{

void App::OnLaunched(Microsoft::UI::Xaml::LaunchActivatedEventArgs const&)
{
    m_window = make<MainWindow>();
    m_window.Activate();
}

} // namespace winrt::Sample::implementation
