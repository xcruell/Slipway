#include "pch.h"
#include "Slipway/Settings/CommonCards.h"

#include "Slipway.Core/Language/Language.h"
#include "Slipway.Core/Platform/ProgramRegistration.h"
#include "Slipway.Core/Platform/SlipwayVersion.h"
#include "Slipway.Core/Platform/StandbyProcess.h"
#include "Slipway.Core/Platform/WindowsShell.h"
#include "Slipway/Controls/SettingsCard.h"
#include "Slipway/Controls/StyledElements.h"
#include "Slipway/Controls/SwitchButton.h"
#include "Slipway/Controls/ValueSlider.h"
#include "Slipway/Settings/LanguageChoices.h"
#include "Slipway/Settings/WhatsNew.h"
#include "Slipway/Themes/ThemeResource.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;

namespace
{

Controls::HyperlinkButton CreateRepositoryLink(std::wstring_view repository)
{
    const std::wstring address = std::format(L"github.com/{}", repository);
    Controls::HyperlinkButton link;
    link.Style(ThemeResource<Style>(L"LinkStyle"));
    link.Content(winrt::box_value(address));
    link.NavigateUri(winrt::Windows::Foundation::Uri{L"https://" + address});
    return link;
}

// An icon, a title with a detail below, and optionally something on the right side.
Controls::Border CreateAboutRow(Media::ImageSource const& icon, std::wstring_view title,
                                std::wstring_view detail, FrameworkElement const& action)
{
    Controls::Grid content;
    content.ColumnSpacing(ThemeResource<double>(L"MenuColumnSpacing"));
    const auto add = [&](FrameworkElement const& element, GridLength width) {
        Controls::ColumnDefinition column;
        column.Width(width);
        content.ColumnDefinitions().Append(column);
        element.VerticalAlignment(VerticalAlignment::Center);
        Controls::Grid::SetColumn(element, static_cast<int32_t>(content.Children().Size()));
        content.Children().Append(element);
    };
    add(CreateIcon(icon, L"AboutIconSize"), GridLengthHelper::Auto());
    Controls::StackPanel text;
    text.Children().Append(CreateText(title, L"AboutTitleStyle"));
    text.Children().Append(CreateText(detail, L"AboutDetailStyle"));
    add(text, GridLengthHelper::FromValueAndType(1, GridUnitType::Star));
    if (action)
    {
        action.Margin({});
        add(action, GridLengthHelper::Auto());
    }
    Controls::Border row;
    row.Style(ThemeResource<Style>(L"AboutRowStyle"));
    row.Child(content);
    return row;
}

// For something that Windows remembers instead of the settings. If Windows refuses, the switch goes back.
void AddWindowsSwitch(Controls::StackPanel const& card, const std::wstring& name, ErrorReporter& errors,
                      std::function<bool()> isOn, std::function<void(bool)> change)
{
    const auto shown = std::make_shared<winrt::weak_ref<Controls::Primitives::ToggleButton>>();
    const auto button = CreateSwitchButton(winrt::hstring{name}, isOn(), errors,
                                           [isOn, shown, change = std::move(change)](bool wanted) {
                                               const auto update = wil::scope_exit([&] {
                                                   if (const auto own = shown->get())
                                                   {
                                                       own.IsChecked(isOn());
                                                   }
                                               });
                                               change(wanted);
                                           });
    *shown = winrt::make_weak(button);
    card.Children().Append(button);
}

} // namespace

void AddLanguageCard(TopicsPage& page, CollapsibleSections& sections, UserSettings& settings,
                     IconProvider& icons, ErrorReporter& errors, std::function<void()> changed)
{
    const Texts& texts = CurrentTexts();
    const auto card = AddCard(page.Page(), sections, texts.language(), L"settings.language");
    const auto label = CreateText(texts.languageHint(), L"SettingNameStyle");
    label.Margin(ThemeResource<Thickness>(L"SettingRowMargin"));
    card.Children().Append(label);
    AddLanguageChoices(card, settings, icons, errors, std::move(changed));
}

void AddScrollingCard(TopicsPage& page, CollapsibleSections& sections, WheelScrolling& scrolling,
                      ErrorReporter& errors)
{
    const Texts& texts = CurrentTexts();
    const auto card = AddCard(page.Page(), sections, texts.scrolling(), L"settings.scrolling");
    constexpr double Percent = 100;
    const ValueSlider speed{{.name = texts.scrollSpeed(),
                             .unit = L"%",
                             .factor = Percent,
                             .minimum = WheelScrolling::MinimumSpeed,
                             .maximum = WheelScrolling::MaximumSpeed,
                             .step = ThemeResource<double>(L"ScrollSpeedSliderStep"),
                             .read = [&scrolling] { return scrolling.Speed(); },
                             .write = [&scrolling](double value) { scrolling.Speed(value); },
                             .reset = [&scrolling] { scrolling.ResetSpeed(); }},
                            errors};
    card.Children().Append(speed.Element());
}

void AddAboutCard(TopicsPage& page, CollapsibleSections& sections, const AboutProgram& about,
                  IconProvider& icons, ErrorReporter& errors)
{
    const Texts& texts = CurrentTexts();
    const auto card =
        AddCard(page.Page(), sections, texts.about(about.program.name).c_str(), L"settings.about");
    const auto logo = CreateIcon(icons.Get(about.logo), L"LogoSize");
    logo.HorizontalAlignment(HorizontalAlignment::Left);
    logo.Margin(ThemeResource<Thickness>(L"SettingRowMargin"));
    card.Children().Append(logo);
    Controls::StackPanel author;
    author.Orientation(Controls::Orientation::Horizontal);
    author.Children().Append(CreateText(texts.madeBy(about.author), L"AuthorStyle"));
    author.Children().Append(CreateRepositoryLink(about.program.repository));
    card.Children().Append(author);

    Controls::StackPanel rows;
    rows.Spacing(ThemeResource<double>(L"AboutRowSpacing"));
    rows.Margin(ThemeResource<Thickness>(L"SettingRowMargin"));
    card.Children().Append(rows);
    const auto licenses = AddButton(rows, texts.openLicenses(), errors, about.openLicenses);
    rows.Children().Clear();
    rows.Children().Append(CreateAboutRow(icons.Get(about.logo),
                                          std::format(L"{} {}", about.program.name, about.version),
                                          texts.license(), licenses));
    rows.Children().Append(CreateAboutRow(icons.Get(Icon::Slipway), texts.madeWith(SlipwayVersion),
                                          texts.aboutSlipway(), CreateRepositoryLink(SlipwayRepository)));
    rows.Children().Append(CreateAboutRow(icons.Get(Icon::Look), texts.credits(), about.credits, nullptr));
}

void AddOtherProgramsCard(TopicsPage& page, CollapsibleSections& sections, const ProgramIdentity& program,
                          ErrorReporter& errors)
{
    const Texts& texts = CurrentTexts();
    const auto card = AddCard(page.Page(), sections, texts.otherPrograms(), L"settings.otherPrograms");
    AddHint(card, texts.findableHint(program.name));
    const std::filesystem::path file = StartedProgram(program);
    AddWindowsSwitch(
        card, texts.findable(program.name), errors, [program, file] { return IsRegistered(program, file); },
        [program, file](bool isOn) { isOn ? Register(program, file) : Unregister(program); });
}

void AddFileTypesCard(TopicsPage& page, CollapsibleSections& sections, const ProgramIdentity& program,
                      std::vector<FileType> types, ErrorReporter& errors)
{
    const Texts& texts = CurrentTexts();
    const auto card = AddCard(page.Page(), sections, texts.fileTypes(), L"settings.fileTypes");
    AddHint(card, texts.offerForFilesHint());
    const FileTypeRegistration registration{program, StartedProgram(program)};
    AddWindowsSwitch(
        card, texts.offerForFiles(program.name), errors, [registration] { return registration.IsOn(); },
        [registration, types = std::move(types)](bool isOn) {
            isOn ? registration.TurnOn(types) : registration.TurnOff();
        });
    AddButton(card, texts.chooseStandardPrograms(), errors,
              [] { OpenWithWindows(L"ms-settings:defaultapps"); });
}

void AddStandbySwitch(Controls::StackPanel const& card, const ProgramIdentity& program,
                      UserSettings& settings, ErrorReporter& errors)
{
    const Texts& texts = CurrentTexts();
    card.Children().Append(
        CreateSwitchButton(winrt::hstring{texts.staysReady(program.name)}, settings.Current().staysReady,
                           errors, [program, &settings](bool isOn) {
                               settings.Change([isOn](Settings& values) { values.staysReady = isOn; });
                               if (!isOn)
                               {
                                   StandbyProcess::End(program);
                               }
                           }));
    AddHint(card, texts.staysReadyHint());
}

void AddUpdateCard(TopicsPage& page, CollapsibleSections& sections, UpdateViewModel& updates,
                   DialogQueue& dialogs, WheelScrolling& scrolling, ErrorReporter& errors,
                   std::function<void()> closeProgram)
{
    const auto card = AddCard(page.Page(), sections, CurrentTexts().updates(), L"settings.updates");
    const auto status = AddHint(card, {});
    Automation::AutomationProperties::SetLiveSetting(status,
                                                     Automation::Peers::AutomationLiveSetting::Polite);
    const auto next = AddButton(card, L"", errors, [&updates, closeProgram = std::move(closeProgram)] {
        updates.GoOn(closeProgram);
    });
    page.KeepUpdated([&updates, status, next] {
        status.Text(updates.Status());
        next.Content(winrt::box_value(updates.NextStepName()));
        next.IsEnabled(updates.CanGoOn());
    });
    AddButton(card, CurrentTexts().whatsNew(), errors,
              [weakCard = winrt::make_weak(card), &dialogs, &scrolling] {
                  if (const auto owner = weakCard.get())
                  {
                      ShowWhatsNew(owner, dialogs, scrolling);
                  }
              });
}

} // namespace slipway
