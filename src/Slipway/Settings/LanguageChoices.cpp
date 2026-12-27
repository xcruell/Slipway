#include "pch.h"
#include "Slipway/Settings/LanguageChoices.h"

#include "Slipway/Controls/ChoiceButton.h"
#include "Slipway/Controls/StyledElements.h"
#include "Slipway/Themes/ThemeResource.h"

namespace slipway
{

using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;

void AddLanguageChoices(Panel const& panel, UserSettings& settings, IconProvider& icons,
                        ErrorReporter& errors, std::function<void()> changed)
{
    VariableSizedWrapGrid grid;
    grid.Orientation(Orientation::Horizontal);
    grid.ItemHeight(ThemeResource<double>(L"LanguageChoiceHeight"));
    grid.MaximumRowsOrColumns(4);
    const auto add = [&](const wchar_t* name, const wchar_t* tag, IconProvider::ImageSource const& flag) {
        StackPanel content;
        content.Orientation(Orientation::Horizontal);
        // As wide as the button, so that all flags are below each other.
        content.Width(ThemeResource<double>(L"LanguageContentWidth"));
        content.Spacing(ThemeResource<double>(L"LanguageFlagSpacing"));
        if (flag)
        {
            content.Children().Append(CreateIcon(flag, L"LanguageFlagSize"));
        }
        TextBlock text;
        text.Text(name);
        content.Children().Append(text);
        const auto button = CreateChoiceButton(
            name, content, settings.Current().language == tag, errors, [&settings, changed, tag] {
                settings.Change([tag](Settings& values) { values.language = tag; });
                changed();
            });
        button.Width(ThemeResource<double>(L"LanguageChoiceWidth"));
        grid.Children().Append(button);
    };
    add(CurrentTexts().languageLikeWindows(), L"", nullptr);
    for (const Language& language : AllLanguages())
    {
        add(language.name, language.tag, icons.Flag(language));
    }
    panel.Children().Append(grid);
}

} // namespace slipway
