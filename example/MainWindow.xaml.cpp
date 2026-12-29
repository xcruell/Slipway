#include "pch.h"
#include "MainWindow.xaml.h"
#if __has_include("MainWindow.g.cpp")
#include "MainWindow.g.cpp"
#endif

#include "Pages/Pages.h"
#include "Slipway.Core/Platform/WindowsShell.h"
#include "Slipway.Core/Language/Language.h"
#include "Slipway/Controls/CommandSearch.h"
#include "Slipway/Settings/CommonCards.h"
#include "Slipway/Settings/ShortcutsCard.h"
#include "Slipway/Controls/UnsavedChanges.h"
#include "Slipway/Settings/Slipway.AppearanceView.xaml.h"
#include "Slipway/Settings/Welcome.h"
#include "Slipway/Settings/WhatsNew.h"

namespace winrt::Example::implementation
{

namespace Icon = example::Icon;
using Slipway::implementation::TopicsPage;

MainWindow::MainWindow(example::Services& services, std::function<void()> changeLanguage,
                       std::optional<Takeover> takeover)
    : m_services{services}, m_changeLanguage{std::move(changeLanguage)}, m_takeover{std::move(takeover)}
{
}

void MainWindow::InitializeComponent()
{
    MainWindowT::InitializeComponent();
    m_frame = std::make_unique<slipway::WindowFrame>(*this, WindowSurface(), TitleBarView(),
                                                     m_services.platform, m_services.errors);
    m_glass = make_self<slipway::DesktopGlass>(AppWindow(), m_frame->Backdrop(), DesktopLayer(),
                                               m_services.wallpaper, m_services.errors);
    m_services.themes.Connect(WindowSurface(), {DesktopLayer(), ImageLayer(), PaneSurface()}, m_glass);
    m_services.background->Connect(ImageLayer(), {.row = 1, .rows = 2});
    m_services.notices.Connect(WindowSurface());
    m_services.chooser.Connect(WindowSurface());
    TitleBarView().Logo(m_services.icons.Get(Icon::Slipway));
    AddCommands();
    m_frame->AskBeforeClosing([weakSelf = get_weak()] {
        const auto self = weakSelf.get();
        return !self || self->MayClose();
    });
    m_updatesChanged = m_services.updates.Changed([weakSelf = get_weak()] {
        if (const auto self = weakSelf.get())
        {
            self->m_services.errors.Guard(L"Updates", [&] { self->m_page->Update(); });
        }
    });
    Activated([weakSelf = get_weak()](auto&&, auto&&) {
        if (const auto self = weakSelf.get())
        {
            self->m_services.errors.Guard(L"Glass", [&] { self->m_glass->Refresh(); });
        }
    });
    Closed([weakSelf = get_weak()](auto&&, auto&&) {
        if (const auto self = weakSelf.get())
        {
            self->Finish();
        }
    });
    slipway::TellAboutUpdate(WindowSurface(), example::Identity.name, example::Version,
                             {m_services.settings, m_services.dialogs, m_services.notices,
                              m_services.scrolling, m_services.errors});
    slipway::WelcomeAtFirstStart(
        WindowSurface(), example::Identity.name, Icon::Slipway,
        {m_services.settings, m_services.themes, m_services.icons, m_services.dialogs, m_services.errors},
        m_changeLanguage);
    if (auto takeover = std::exchange(m_takeover, std::nullopt))
    {
        // The user has just changed the language there, or at the very first start.
        if (m_services.settings.Current().shared.isFirstStart)
        {
            ShowExamples();
        }
        else
        {
            ShowSettings();
            m_page->Open(m_languageTopic);
        }
        m_frame->TakePlace(takeover->place, std::move(takeover->arrived));
        return;
    }
    m_frame->Restore(m_services.settings.Current().shared.window);
    ShowExamples();
}

MainWindow::Takeover MainWindow::HandOver(std::function<void()> arrived)
{
    m_isReplaced = true;
    m_frame->SkipAnimations(true);
    return {m_frame->Place(), std::move(arrived)};
}

void MainWindow::Finish()
{
    m_services.errors.Guard(L"Glass", [&] { m_glass->Disconnect(); });
    m_services.updates.Changed(m_updatesChanged);
    m_commands.reset();
    if (m_isReplaced)
    {
        return;
    }
    m_services.dialogs.Clear();
    m_services.errors.Guard(L"Notices", [&] { m_services.notices.Disconnect(); });
    m_services.errors.Guard(L"Window", [&] {
        m_services.settings.Change(
            [&](example::Settings& settings) { settings.shared.window = m_frame->Position(); });
    });
    m_services.errors.Guard(L"Settings", [&] { m_services.settings.SaveNow(); });
    m_services.errors.Guard(L"Update", [&] { m_services.updates.InstallAfterClosing(); });
}

void MainWindow::AddCommands()
{
    using Windows::System::VirtualKey;
    using Windows::System::VirtualKeyModifiers;
    constexpr auto Control = VirtualKeyModifiers::Control;
    constexpr auto Shift = VirtualKeyModifiers::Shift;
    const slipway::Texts& texts = slipway::CurrentTexts();
    m_commands = std::make_unique<slipway::WindowCommands>(WindowSurface(), m_services.shortcuts,
                                                           m_services.icons, m_services.errors);
    const auto add = [this](slipway::CommandName id, const wchar_t* name, slipway::IconName icon,
                            slipway::Shortcut shortcut, void (MainWindow::*execute)(),
                            Microsoft::UI::Xaml::Controls::Button const& button = nullptr) {
        m_commands->Add({.id = id,
                         .name = name,
                         .shortcut = std::move(shortcut),
                         .canExecute = [] { return true; },
                         .execute =
                             [weakSelf = get_weak(), execute] {
                                 if (const auto self = weakSelf.get())
                                 {
                                     ((*self).*execute)();
                                 }
                             },
                         .isChecked = [] { return false; },
                         .icon = icon},
                        button);
    };
    add({L"settings"}, texts.settings(), Icon::Settings, {static_cast<VirtualKey>(VK_OEM_COMMA), Control},
        &MainWindow::ToggleSettings, SettingsButton());
    add({L"commandSearch"}, texts.commandSearch(), Icon::Keyboard, {VirtualKey::P, Control | Shift},
        &MainWindow::SearchCommands);
    add({L"lightOrDark"}, L"Switch between light and dark", Icon::Look, {VirtualKey::D, Control},
        &MainWindow::SwitchLightAndDark);
    add({L"notice"}, L"Show a notice", Icon::Properties, {VirtualKey::F8}, &MainWindow::ShowNotice);
}

bool MainWindow::MayClose()
{
    const auto& documents = m_services.documents.All();
    const auto changed = std::ranges::find_if(documents, [](const auto& entry) { return entry->isChanged; });
    if (changed == documents.end())
    {
        return true;
    }
    if (!m_services.dialogs.IsShowing())
    {
        const auto goOn = [weakSelf = get_weak(), document = *changed] {
            document->isChanged = false;
            if (const auto self = weakSelf.get(); self && self->MayClose())
            {
                self->Close();
            }
        };
        slipway::AskAboutUnsavedChanges(WindowSurface(), (*changed)->name, goOn, goOn, m_services.dialogs);
    }
    return false;
}

void MainWindow::ToggleSettings()
{
    m_isShowingSettings ? ShowExamples() : ShowSettings();
}

void MainWindow::SearchCommands()
{
    if (m_services.dialogs.IsShowing())
    {
        return;
    }
    std::vector<slipway::Command> commands = m_commands->All();
    std::erase_if(commands, [](const slipway::Command& command) {
        return *command.id == slipway::CommandName{L"commandSearch"};
    });
    slipway::ShowCommandSearch(WindowSurface(), std::move(commands), m_services.dialogs, m_services.icons,
                               m_services.errors);
}

void MainWindow::SwitchLightAndDark()
{
    const bool isDark = WindowSurface().ActualTheme() == Microsoft::UI::Xaml::ElementTheme::Dark;
    m_services.themes.Choose(isDark ? slipway::Appearance::Light : slipway::Appearance::Dark);
}

void MainWindow::ShowNotice()
{
    m_services.notices.Show(L"A notice");
}

void MainWindow::ShowExamples()
{
    m_isShowingSettings = false;
    m_page = make_self<TopicsPage>(L"What Slipway offers", m_services.scrolling, m_services.icons,
                                   m_services.errors, nullptr);
    PageHost().Child(*m_page);
    const auto add = [this](const wchar_t* name, slipway::IconName icon, example::ShowPage show) {
        return m_page->AddTopic(name, icon, [this, show] { show(m_page->Page(), m_services); });
    };
    add(L"Controls", Icon::Mouse, example::ShowControls);
    add(L"Lists", Icon::Files, example::ShowLists);
    add(L"Dialogs", Icon::Edit, example::ShowDialogs);
    add(L"Notices and progress", Icon::Properties, example::ShowNotices);
    add(L"Menus", Icon::Keyboard, example::ShowMenus);
    add(L"Tabs and files", Icon::Files, example::ShowDocuments);
    add(L"Split view", Icon::Recent, example::ShowSplitView);
    add(L"Colors and icons", Icon::Look, example::ShowColorsAndIcons);
    add(L"Windows", Icon::Folder, example::ShowWindowsParts);
    m_page->OpenLast(m_services.examplesPlace);
}

void MainWindow::ShowSettings()
{
    m_isShowingSettings = true;
    const slipway::Texts& texts = slipway::CurrentTexts();
    m_page = make_self<TopicsPage>(texts.settings(), m_services.scrolling, m_services.icons,
                                   m_services.errors, [weakSelf = get_weak()] {
                                       if (const auto self = weakSelf.get())
                                       {
                                           self->ShowExamples();
                                       }
                                   });
    PageHost().Child(*m_page);
    m_page->AddTopic(texts.appearance(), Icon::Look, [this] {
        m_page->Page().Children().Append(make<Slipway::implementation::AppearanceView>(
            m_services.themes, m_services.background, m_services.chooser,
            [] { slipway::OpenWithWindows(L"ms-settings:colors"); }, m_services.sections, m_services.icons,
            m_services.errors));
    });
    m_page->AddTopic(texts.mouseAndKeyboard(), Icon::Mouse, [this] {
        slipway::AddScrollingCard(*m_page, m_services.sections, m_services.scrolling, m_services.errors);
        slipway::AddShortcutsCard(
            *m_page, m_services.sections, [this] { return m_commands->All(); }, {}, m_services.shortcuts,
            m_services.icons, m_services.errors);
    });
    m_languageTopic = m_page->AddTopic(texts.language(), Icon::Language, [this] {
        slipway::AddLanguageCard(*m_page, m_services.sections, m_services.settings, m_services.icons,
                                 m_services.errors, m_changeLanguage);
    });
    m_page->AddTopic(texts.about(example::Identity.name).c_str(), Icon::Update, [this] {
        slipway::AddAboutCard(
            *m_page, m_services.sections,
            {.program = example::Identity,
             .version = example::Version,
             .author = L"xcruell",
             .logo = Icon::Slipway,
             .credits =
                 L"Fluent UI System Icons (© Microsoft Corporation, MIT, partly modified) and circle-flags "
                 L"(MIT).",
             .openLicenses =
                 [] { slipway::OpenWithWindows((slipway::ProgramDirectory() / L"licenses").wstring()); }},
            m_services.icons, m_services.errors);
        slipway::AddOtherProgramsCard(*m_page, m_services.sections, example::Identity, m_services.errors);
        slipway::AddUpdateCard(*m_page, m_services.sections, m_services.updates, m_services.dialogs,
                               m_services.scrolling, m_services.errors, [weakSelf = get_weak()] {
                                   if (const auto self = weakSelf.get())
                                   {
                                       self->Close();
                                   }
                               });
    });
    m_page->OpenLast(m_services.settingsPlace);
}

} // namespace winrt::Example::implementation
