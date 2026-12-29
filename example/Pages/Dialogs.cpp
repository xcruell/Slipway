#include "pch.h"
#include "Pages/Pages.h"

#include "Slipway.Core/Platform/WindowsShell.h"
#include "Slipway.Core/Language/Language.h"
#include "Slipway/Controls/SettingsCard.h"
#include "Slipway/Controls/StyledElements.h"
#include "Slipway/Themes/ThemeResource.h"

namespace example
{

using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;

void ShowDialogs(Panel const& page, Services& services)
{
    auto& errors = services.errors;
    const auto card = slipway::AddCard(page, services.sections, L"Dialogs", L"example.dialogs");
    const auto answer = slipway::AddHint(card, L"No answer yet.");
    slipway::AddButton(card, L"Ask a question", errors, [&services, answer] {
        const auto dialog = slipway::BuildDialog(
            answer, L"Move the file?", slipway::CreateText(L"It goes to the recycle bin.", L"FormTextStyle"));
        dialog.PrimaryButtonText(L"Move");
        dialog.PrimaryButtonStyle(slipway::ThemeResource<Style>(L"DangerButtonStyle"));
        dialog.CloseButtonText(slipway::CurrentTexts().cancel());
        services.dialogs.Show(dialog, [answer](ContentDialogResult chosen) {
            answer.Text(chosen == ContentDialogResult::Primary ? L"Moved, but only as an example."
                                                               : L"Cancelled.");
        });
    });
    slipway::AddButton(card, L"Fill in a form", errors, [&services, answer] {
        StackPanel fields;
        const auto name = slipway::AddField(fields, L"Name", L"");
        const auto problem = slipway::CreateText(L"", L"ProblemTextStyle");
        fields.Children().Append(problem);
        const auto dialog = slipway::BuildDialog(answer, L"A form", fields);
        dialog.PrimaryButtonText(L"OK");
        dialog.CloseButtonText(slipway::CurrentTexts().cancel());
        slipway::ShowForm(
            dialog,
            [name, problem] {
                problem.Text(name.Text().empty() ? L"Please enter a name." : L"");
                return !name.Text().empty();
            },
            [name, answer] { answer.Text(std::format(L"Hello {}!", name.Text())); }, services.dialogs,
            services.errors);
    });
    slipway::AddButton(card, L"Two at once", errors, [&services, answer] {
        for (const wchar_t* const title : {L"The first one", L"The second one waited"})
        {
            const auto dialog = slipway::BuildDialog(
                answer, title, slipway::CreateText(L"Only one can be visible.", L"FormTextStyle"));
            dialog.CloseButtonText(L"OK");
            services.dialogs.Show(dialog, [](ContentDialogResult) {});
        }
    });

    const auto failures = slipway::AddCard(page, services.sections, L"Errors", L"example.errors");
    slipway::AddHint(failures,
                     L"Unexpected errors are written to the log and shown, and the program goes on.");
    slipway::AddButton(failures, L"Cause an error", errors,
                       [] { THROW_HR_MSG(E_FAIL, "Caused on purpose"); });
    slipway::AddButton(failures, L"Open the folder of the log", errors,
                       [] { slipway::OpenWithWindows(slipway::LogDirectory(Identity).wstring()); });
}

} // namespace example
