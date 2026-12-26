#include "pch.h"
#include "Slipway/Settings/CommonCards.h"

#include "Slipway.Core/Language/Language.h"
#include "Slipway.Core/Platform/SlipwayVersion.h"
#include "Slipway/Controls/SettingsCard.h"
#include "Slipway/Controls/StyledElements.h"
#include "Slipway/Controls/ValueSlider.h"
#include "Slipway/Themes/ThemeResource.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;

namespace
{

// A text, and the address of a repository on GitHub beside it.
void AddWithLink(Controls::Panel const& card, std::wstring_view text, const wchar_t* style,
                 std::wstring_view repository)
{
    const std::wstring address = std::format(L"github.com/{}", repository);
    Controls::HyperlinkButton link;
    link.Style(ThemeResource<Style>(L"LinkStyle"));
    link.Content(winrt::box_value(address));
    link.NavigateUri(winrt::Windows::Foundation::Uri{L"https://" + address});
    Controls::StackPanel row;
    row.Orientation(Controls::Orientation::Horizontal);
    row.Children().Append(CreateText(text, style));
    row.Children().Append(link);
    card.Children().Append(row);
}

} // namespace

void AddLanguageCard(TopicsPage& page, CollapsibleSections& sections, UserSettings& settings,
                     ErrorReporter& errors, std::function<void()> changed)
{
    const Texts& texts = CurrentTexts();
    const auto card = AddCard(page.Page(), sections, texts.language(), L"settings.language");
    std::vector<SettingChoice> choices;
    const auto add = [&](const wchar_t* name, const wchar_t* tag) {
        choices.push_back({name, settings.Current().language == tag, [&settings, changed, tag] {
                               settings.Change([tag](Settings& values) { values.language = tag; });
                               changed();
                           }});
    };
    add(texts.languageLikeWindows(), L"");
    for (const Language& language : AllLanguages())
    {
        add(language.name, language.tag);
    }
    AddChoices(card, texts.languageHint(), std::move(choices), errors);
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
                             .reset = [&scrolling] { scrolling.Speed(1); }},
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
    AddWithLink(card, texts.madeBy(about.author), L"AuthorStyle", about.program.repository);
    AddHint(card, texts.license(about.version, about.program.name));
    AddWithLink(card, texts.madeWith(SlipwayVersion), L"SettingsTextStyle", SlipwayRepository);
    AddHint(card, about.credits);
    AddButton(card, texts.openLicenses(), errors, about.openLicenses);
}

void AddUpdateCard(TopicsPage& page, CollapsibleSections& sections, UpdateViewModel& updates,
                   ErrorReporter& errors, std::function<void()> closeProgram)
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
}

} // namespace slipway
