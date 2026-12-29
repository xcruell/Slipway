#include "pch.h"
#include "Slipway/Settings/WhatsNew.h"

#include "Slipway.Core/Language/Language.h"
#include "Slipway.Core/Updates/ReleaseNotes.h"
#include "Slipway/Controls/StyledElements.h"
#include "Slipway/Themes/ThemeResource.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;

namespace
{

Grid CreateChange(const std::wstring& text)
{
    Border point;
    point.Style(ThemeResource<Style>(L"ChangePointStyle"));
    const auto change = CreateText(text, L"ChangeTextStyle");
    Grid::SetColumn(change, 1);
    Grid row;
    ColumnDefinition pointColumn;
    pointColumn.Width(GridLengthHelper::Auto());
    row.ColumnDefinitions().ReplaceAll({pointColumn, ColumnDefinition{}});
    row.Children().ReplaceAll({point, change});
    return row;
}

} // namespace

void ShowWhatsNew(FrameworkElement const& owner, DialogQueue& dialogs, WheelScrolling& scrolling)
{
    const std::vector<ReleaseNotes> notes = ReadReleaseNotes(ReleaseNotesDirectory(), CurrentLanguage().tag);
    if (notes.empty())
    {
        return;
    }
    StackPanel changes;
    changes.Margin(ThemeResource<Thickness>(L"WhatsNewMargin"));
    for (const ReleaseNotes& version : notes)
    {
        changes.Children().Append(CreateText(version.version.Text(), L"WelcomeHeadingStyle"));
        for (const std::wstring& change : version.changes)
        {
            changes.Children().Append(CreateChange(change));
        }
    }
    ScrollView view;
    view.Content(changes);
    view.Width(ThemeResource<double>(L"WhatsNewWidth"));
    view.MaxHeight(ThemeResource<double>(L"WhatsNewMaxHeight"));
    scrolling.Enable(view);
    const auto dialog = BuildDialog(owner, CurrentTexts().whatsNew(), view);
    dialog.CloseButtonText(CurrentTexts().close());
    dialogs.Show(dialog, [](ContentDialogResult) {});
}

void TellAboutUpdate(FrameworkElement const& owner, const wchar_t* programName, const wchar_t* version,
                     const WhatsNewServices& services)
{
    const Settings& settings = services.settings.Current();
    const bool isNew = IsNewToUser(settings.seenVersion, version, settings.isFirstStart);
    if (settings.seenVersion != version)
    {
        services.settings.Change([version](Settings& values) { values.seenVersion = version; });
    }
    if (!isNew)
    {
        return;
    }
    // A notice disappears after a while, so it has to wait until somebody can see it.
    const auto token = std::make_shared<winrt::event_token>();
    *token = owner.Loaded([token, programName, version, services](auto const& sender, auto&&) {
        services.errors.Guard(L"What is new", [&] {
            const auto window = sender.template as<FrameworkElement>();
            window.Loaded(*token);
            services.notices.Show(
                CurrentTexts().wasUpdated(programName, version),
                Notices::Action{CurrentTexts().whatsNew(), [weakWindow = winrt::make_weak(window), services] {
                                    if (const auto shown = weakWindow.get())
                                    {
                                        ShowWhatsNew(shown, services.dialogs, services.scrolling);
                                    }
                                }});
        });
    });
}

} // namespace slipway
