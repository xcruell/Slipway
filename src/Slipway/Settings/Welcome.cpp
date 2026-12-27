#include "pch.h"
#include "Slipway/Settings/Welcome.h"

#include "Slipway.Core/Language/Language.h"
#include "Slipway/Controls/StyledElements.h"
#include "Slipway/Settings/LanguageChoices.h"
#include "Slipway/Settings/StyleChoices.h"
#include "Slipway/Themes/ThemeResource.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;

namespace
{

void Greet(FrameworkElement const& owner, const wchar_t* programName, IconName logo,
           const WelcomeServices& services, std::function<void()> changeLanguage)
{
    const Texts& texts = CurrentTexts();
    StackPanel content;
    const auto dialog = BuildDialog(owner, texts.welcome(programName), content);
    dialog.Resources().Insert(winrt::box_value(L"ContentDialogMaxWidth"),
                              winrt::box_value(ThemeResource<double>(L"WelcomeMaxWidth")));
    dialog.Resources().Insert(winrt::box_value(L"ContentDialogMaxHeight"),
                              winrt::box_value(ThemeResource<double>(L"WelcomeMaxHeight")));
    dialog.PrimaryButtonText(texts.letsGo());

    const auto addGroup = [&](std::wstring_view name) {
        content.Children().Append(CreateText(name, L"WelcomeHeadingStyle"));
        VariableSizedWrapGrid group;
        group.Orientation(Orientation::Horizontal);
        content.Children().Append(group);
        return group;
    };
    const auto image = CreateIcon(services.icons.Get(logo), L"LogoSize");
    const auto hint = CreateText(texts.welcomeHint(), L"WelcomeHintStyle");
    Grid::SetColumn(hint, 1);
    Grid greeting;
    ColumnDefinition logoColumn;
    logoColumn.Width(GridLengthHelper::Auto());
    greeting.ColumnDefinitions().ReplaceAll({logoColumn, ColumnDefinition{}});
    greeting.Children().ReplaceAll({image, hint});
    content.Children().Append(greeting);

    const auto isLanguageChosen = std::make_shared<bool>(false);
    content.Children().Append(CreateText(texts.language(), L"WelcomeHeadingStyle"));
    const auto languageChanged = [isLanguageChosen, &settings = services.settings,
                                  weakDialog = winrt::make_weak(dialog)] {
        // Like Windows may be the language that is shown already.
        if (&ChooseLanguage(settings.Current().language, WindowsLanguages()) == &CurrentLanguage())
        {
            return;
        }
        *isLanguageChosen = true;
        if (const auto open = weakDialog.get())
        {
            open.Hide();
        }
    };
    AddLanguageChoices(content, services.settings, services.icons, services.errors, languageChanged);
    const auto styles = addGroup(texts.colorStyle());
    styles.ItemHeight(ThemeResource<double>(L"StyleChoiceHeight"));
    styles.MaximumRowsOrColumns(6);
    AddStyleChoices(styles, services.themes, services.errors, [] {});
    // It needs more settings than there are here.
    styles.Children().RemoveAtEnd();
    const auto modes = addGroup(texts.mode());
    // The dialog is not a part of the window, and does not follow it by itself.
    AddModeChoices(modes, services.themes, services.errors,
                   [owner = winrt::make_weak(owner), weakDialog = winrt::make_weak(dialog)] {
                       const auto open = weakDialog.get();
                       if (const auto window = owner.get(); open && window)
                       {
                           open.RequestedTheme(window.ActualTheme());
                       }
                   });

    services.dialogs.Show(dialog, [isLanguageChosen, &settings = services.settings,
                                   changeLanguage = std::move(changeLanguage)](ContentDialogResult) {
        if (*isLanguageChosen)
        {
            // The new window goes on with this in the chosen language.
            changeLanguage();
            return;
        }
        settings.Change([](Settings& values) { values.isFirstStart = false; });
    });
}

} // namespace

void WelcomeAtFirstStart(FrameworkElement const& owner, const wchar_t* programName, IconName logo,
                         const WelcomeServices& services, std::function<void()> changeLanguage)
{
    if (!services.settings.Current().isFirstStart)
    {
        return;
    }
    // A dialog needs a window that is on the screen.
    const auto token = std::make_shared<winrt::event_token>();
    *token = owner.Loaded([token, programName, logo, services,
                           changeLanguage = std::move(changeLanguage)](auto const& sender, auto&&) {
        services.errors.Guard(L"Welcome", [&] {
            const auto loaded = sender.template as<FrameworkElement>();
            loaded.Loaded(*token);
            Greet(loaded, programName, logo, services, changeLanguage);
        });
    });
}

} // namespace slipway
