#include "pch.h"
#include "App.xaml.h"

#include "Slipway/Composition/ProgramLanguage.h"
#include "Slipway/Updates/UpdateInstallation.h"

namespace winrt::Example::implementation
{

App::App()
{
    UnhandledException([this](auto&&, Microsoft::UI::Xaml::UnhandledExceptionEventArgs const& args) {
        if (m_services)
        {
            m_services->errors.Report(L"Unexpected error", args.Message());
        }
    });
}

void App::OnLaunched(Microsoft::UI::Xaml::LaunchActivatedEventArgs const&)
{
    try
    {
        m_services = std::make_unique<example::Services>();
        slipway::ApplyLanguage(m_services->settings.Current().shared.language);
        if (slipway::ContinueUpdate(
                {example::Identity, m_services->internetThread, m_services->files, m_services->errors, {}},
                slipway::StartOptions::Parse(GetCommandLineW()), m_services->updates,
                [strong = get_strong()] { strong->Exit(); }))
        {
            return;
        }
        OpenWindow(std::nullopt);
    }
    catch (...)
    {
        slipway::ErrorReporter::ShowMessage(example::Identity, L"Startup",
                                            slipway::DescribeCurrentException());
        Exit();
    }
}

void App::OpenWindow(std::optional<MainWindow::Takeover> takeover)
{
    m_window = make_self<MainWindow>(
        *m_services, [strong = get_strong()] { strong->ChangeLanguage(); }, std::move(takeover));
    m_window->Activate();
}

void App::ChangeLanguage()
{
    m_services->languageChange.Apply([strong = get_strong()](std::function<void()> arrived) {
        const auto previous = strong->m_window;
        strong->OpenWindow(previous->HandOver(std::move(arrived)));
        return previous.as<Microsoft::UI::Xaml::Window>();
    });
}

} // namespace winrt::Example::implementation
